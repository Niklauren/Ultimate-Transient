#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace uts;

//==============================================================================
const std::vector<Preset>& uts::factoryPresets()
{
    // Values in plain units (%, ms, Hz, dB, 0/1). Mode: 0 = Full, 1 = Multiband.
    static const std::vector<Preset> presets {
        { "Init", "", {} },

        { "Kick Punch", "Kick", { { param::mode, 1 }, { param::bandAtk[0], 60 }, { param::bandSus[0], -10 }, { param::atkTime, 12 } } },
        { "Kick Short & Tight", "Kick", { { param::mode, 1 }, { param::bandAtk[0], 35 }, { param::bandSus[0], -60 }, { param::susTime, 180 } } },
        { "Kick Click Only", "Kick", { { param::mode, 1 }, { param::bandAtk[1], 55 }, { param::bandAtk[2], 40 }, { param::xLow, 120 } } },
        { "Kick Long Boom", "Kick", { { param::mode, 1 }, { param::bandSus[0], 45 }, { param::susTime, 450 } } },

        { "Snappy Clap", "Clap & Snare", { { param::mode, 1 }, { param::bandAtk[1], 50 }, { param::bandAtk[2], 30 }, { param::bandSus[1], 10 }, { param::atkTime, 8 } } },
        { "Clap Room Up", "Clap & Snare", { { param::sustain, 55 }, { param::susTime, 400 } } },
        { "Clap Dry", "Clap & Snare", { { param::attack, 15 }, { param::sustain, -55 } } },

        { "Crisp Hats", "Hats & Tops", { { param::mode, 1 }, { param::bandAtk[2], 45 }, { param::bandSus[2], -30 }, { param::atkTime, 5 } } },
        { "Shuffle Tops", "Hats & Tops", { { param::mode, 1 }, { param::bandAtk[1], 25 }, { param::bandAtk[2], 40 }, { param::bandSus[2], -15 }, { param::atkTime, 6 } } },
        { "Soft Open Hat", "Hats & Tops", { { param::attack, -35 }, { param::sustain, 20 } } },

        { "Drum Loop Groove", "Loops & Bus", { { param::attack, 30 }, { param::sustain, 15 }, { param::clip, 1 } } },
        { "Drum Bus Glue", "Loops & Bus", { { param::attack, 15 }, { param::sustain, 10 }, { param::mix, 70 }, { param::clip, 1 } } },
        { "Less Room", "Loops & Bus", { { param::attack, 10 }, { param::sustain, -60 } } },
        { "Punch Not Bass", "Loops & Bus", { { param::mode, 1 }, { param::bandAtk[1], 40 }, { param::bandAtk[2], 30 }, { param::bandSus[0], -15 } } },

        { "Bass Pluck", "Bass & Music", { { param::mode, 1 }, { param::bandAtk[0], 40 }, { param::bandAtk[1], 30 }, { param::bandSus[0], -15 }, { param::atkTime, 10 } } },
        { "Pad Fade-In", "Bass & Music", { { param::attack, -80 }, { param::atkTime, 40 } } },
        { "Chord Stab Snap", "Bass & Music", { { param::attack, 40 }, { param::sustain, -30 }, { param::susTime, 200 } } },
    };
    return presets;
}

//==============================================================================
TransientProcessor::TransientProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < historySize; ++i)
    {
        histIn[i].store (0.0f);
        histOut[i].store (0.0f);
        histGain[i].store (0.0f);
    }

    pAttack    = apvts.getRawParameterValue (param::attack);
    pSustain   = apvts.getRawParameterValue (param::sustain);
    pAtkTime   = apvts.getRawParameterValue (param::atkTime);
    pSusTime   = apvts.getRawParameterValue (param::susTime);
    pMix       = apvts.getRawParameterValue (param::mix);
    pOutput    = apvts.getRawParameterValue (param::output);
    pClip      = apvts.getRawParameterValue (param::clip);
    pMode      = apvts.getRawParameterValue (param::mode);
    pXLow      = apvts.getRawParameterValue (param::xLow);
    pXHigh     = apvts.getRawParameterValue (param::xHigh);
    for (int b = 0; b < numBands; ++b)
    {
        pBandAtk[b] = apvts.getRawParameterValue (param::bandAtk[b]);
        pBandSus[b] = apvts.getRawParameterValue (param::bandSus[b]);
        pSolo[b]    = apvts.getRawParameterValue (param::bandSolo[b]);
    }
    pLookahead = apvts.getRawParameterValue (param::lookahead);
    pDelta     = apvts.getRawParameterValue (param::delta);
}

juce::AudioProcessorValueTreeState::ParameterLayout TransientProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto attr = [] (std::function<String (float)> toText)
    {
        return AudioParameterFloatAttributes()
            .withStringFromValueFunction ([toText] (float v, int) { return toText (v); })
            .withValueFromStringFunction ([] (const String& s)
            {
                const auto t = s.toLowerCase();
                float v = t.retainCharacters ("-+.0123456789").getFloatValue();
                if (t.contains ("k")) v *= 1000.0f;
                return v;
            });
    };
    auto pct = [] (float v)
    {
        const int i = roundToInt (v);
        return (i > 0 ? "+" : "") + String (i) + " %";
    };
    auto ms = [] (float v) { return v < 10.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; };
    auto hz = [] (float f) { return f >= 1000.0f ? String (f / 1000.0f, 2) + " kHz" : String (roundToInt (f)) + " Hz"; };

    auto bipolar = [&] (const char* id, const String& name)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                           NormalisableRange<float> (-100.0f, 100.0f, 0.0f), 0.0f,
                                                           attr (pct).withLabel ("%")));
    };

    bipolar (param::attack, "Attack");
    bipolar (param::sustain, "Sustain");

    NormalisableRange<float> atkR (1.0f, 60.0f, 0.0f);
    atkR.setSkewForCentre (12.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { param::atkTime, 1 }, "Attack Time", atkR, 15.0f, attr (ms).withLabel ("ms")));

    NormalisableRange<float> susR (60.0f, 1000.0f, 0.0f);
    susR.setSkewForCentre (250.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { param::susTime, 1 }, "Sustain Time", susR, 250.0f, attr (ms).withLabel ("ms")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { param::mix, 1 }, "Mix",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.0f), 100.0f,
                                                       attr ([] (float v) { return String (roundToInt (v)) + " %"; }).withLabel ("%")));

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { param::output, 1 }, "Output",
                                                       NormalisableRange<float> (-18.0f, 18.0f, 0.0f), 0.0f,
                                                       attr ([] (float v)
                                                       {
                                                           const auto s = String (std::abs (v), 1);
                                                           return (v > 0.049f ? "+" : (v < -0.049f ? "-" : "")) + s + " dB";
                                                       }).withLabel ("dB")));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { param::clip, 1 }, "Clip", false));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { param::mode, 1 }, "Mode", StringArray { "Full", "Multiband" }, 0));

    NormalisableRange<float> xlR (40.0f, 800.0f, 0.0f);
    xlR.setSkewForCentre (160.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { param::xLow, 1 }, "Low / Mid", xlR, 150.0f, attr (hz).withLabel ("Hz")));

    NormalisableRange<float> xhR (1000.0f, 12000.0f, 0.0f);
    xhR.setSkewForCentre (4000.0f);
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { param::xHigh, 1 }, "Mid / High", xhR, 4000.0f, attr (hz).withLabel ("Hz")));

    const char* bandNames[] = { "Low", "Mid", "High" };
    for (int b = 0; b < numBands; ++b)
    {
        bipolar (param::bandAtk[b], String (bandNames[b]) + " Attack");
        bipolar (param::bandSus[b], String (bandNames[b]) + " Sustain");
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { param::bandSolo[b], 1 }, String (bandNames[b]) + " Solo", false));
    }

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { param::lookahead, 1 }, "Lookahead", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { param::delta, 1 }, "Delta", false));
    return layout;
}

bool TransientProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

//==============================================================================
void TransientProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxLookahead = (int) std::ceil (0.0015 * sr);

    fullShaper.prepare (sr);
    for (auto& s : bandShaper)
        s.prepare (sr);
    for (auto& d : delay)
        d.prepare (maxLookahead);
    for (auto& bd : bandDelay)
        for (auto& d : bd)
            d.prepare (maxLookahead);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, samplesPerBlock), 2 };
    lp1.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    hp1.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    lp2.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    hp2.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    ap2.setType (juce::dsp::LinkwitzRileyFilterType::allpass);
    for (auto* f : { &lp1, &hp1, &lp2, &hp2, &ap2 })
        f->prepare (spec);

    mixS.reset (sr, 0.03);
    outS.reset (sr, 0.03);
    mixS.setCurrentAndTargetValue (pMix->load() * 0.01f);
    outS.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    histStep = juce::jmax (1, (int) std::round (0.005 * sr));
    histCounter = 0;
    histInPk = histOutPk = histGainPk = 0.0f;

    lastLookahead = pLookahead->load() > 0.5f;
    updateLatency (lastLookahead);
}

void TransientProcessor::updateLatency (bool on)
{
    lookaheadSamples = on ? maxLookahead : 0;
    setLatencySamples (lookaheadSamples);
}

void TransientProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (2, getTotalNumOutputChannels());
    const int n = buffer.getNumSamples();

    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);
    if (numCh <= 0)
        return;

    const bool la = pLookahead->load() > 0.5f;
    if (la != lastLookahead)
    {
        lastLookahead = la;
        updateLatency (la);
    }
    const int L = lookaheadSamples;

    const bool multi = juce::roundToInt (pMode->load()) == 1;
    const bool deltaOn = pDelta->load() > 0.5f;
    const bool clipOn = pClip->load() > 0.5f;

    const float gA = pAttack->load() * 0.01f, gS = pSustain->load() * 0.01f;
    Settings base;
    base.atkTimeMs = pAtkTime->load();
    base.susTimeMs = pSusTime->load();

    if (! multi)
    {
        base.attack = gA;
        base.sustain = gS;
        fullShaper.update (base);
    }
    else
    {
        for (int b = 0; b < numBands; ++b)
        {
            Settings s = base;
            s.attack = juce::jlimit (-1.0f, 1.0f, gA + pBandAtk[b]->load() * 0.01f);
            s.sustain = juce::jlimit (-1.0f, 1.0f, gS + pBandSus[b]->load() * 0.01f);
            bandShaper[b].update (s);
        }
        const float x1 = juce::jlimit (20.0f, (float) (0.45 * sr), pXLow->load());
        const float x2 = juce::jlimit (x1 * 1.5f, (float) (0.45 * sr), pXHigh->load());
        lp1.setCutoffFrequency (x1);
        hp1.setCutoffFrequency (x1);
        lp2.setCutoffFrequency (x2);
        hp2.setCutoffFrequency (x2);
        ap2.setCutoffFrequency (x2);
    }

    bool soloAny = false, use[numBands] { true, true, true };
    for (int b = 0; b < numBands; ++b)
        soloAny |= pSolo[b]->load() > 0.5f;
    if (multi && soloAny)
        for (int b = 0; b < numBands; ++b)
            use[b] = pSolo[b]->load() > 0.5f;

    mixS.setTargetValue (pMix->load() * 0.01f);
    outS.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));

    float* data[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };
    float pk[2] = { 0.0f, 0.0f };
    float bandShown[numBands] { 0.0f, 0.0f, 0.0f };

    for (int i = 0; i < n; ++i)
    {
        float wet[2] = { 0.0f, 0.0f }, dry[2] = { 0.0f, 0.0f };
        float shownGain = 0.0f;

        if (! multi)
        {
            float det = 0.0f;
            for (int c = 0; c < numCh; ++c)
                det = juce::jmax (det, std::abs (data[c][i]));
            const float g = fullShaper.process (det);
            for (int c = 0; c < numCh; ++c)
            {
                const float d = delay[c].process (data[c][i], L);
                dry[c] = d;
                wet[c] = d * g;
            }
            shownGain = fullShaper.currentGainDb();
        }
        else
        {
            float bands[numBands][2] {};
            for (int c = 0; c < numCh; ++c)
            {
                const float x = data[c][i];
                const float low = ap2.processSample (c, lp1.processSample (c, x));
                const float rest = hp1.processSample (c, x);
                bands[0][c] = low;
                bands[1][c] = lp2.processSample (c, rest);
                bands[2][c] = hp2.processSample (c, rest);
            }
            for (int b = 0; b < numBands; ++b)
            {
                float det = 0.0f;
                for (int c = 0; c < numCh; ++c)
                    det = juce::jmax (det, std::abs (bands[b][c]));
                const float g = bandShaper[b].process (det);
                const float gdb = bandShaper[b].currentGainDb();
                if (std::abs (gdb) > std::abs (bandShown[b])) bandShown[b] = gdb;
                if (use[b] && std::abs (gdb) > std::abs (shownGain)) shownGain = gdb;

                for (int c = 0; c < numCh; ++c)
                {
                    const float d = bandDelay[b][c].process (bands[b][c], L);
                    if (use[b])
                    {
                        dry[c] += d;
                        wet[c] += d * g;
                    }
                }
            }
        }

        const float m = mixS.getNextValue();
        const float og = outS.getNextValue();
        float inPk = 0.0f, outPk = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            float y = deltaOn ? (wet[c] - dry[c]) : dry[c] + m * (wet[c] - dry[c]);
            y *= og;
            if (clipOn && ! deltaOn)
                y = softClip (y);
            data[c][i] = y;
            pk[c] = juce::jmax (pk[c], std::abs (y));
            inPk = juce::jmax (inPk, std::abs (dry[c]));
            outPk = juce::jmax (outPk, std::abs (y));
        }

        // display history
        histInPk = juce::jmax (histInPk, inPk);
        histOutPk = juce::jmax (histOutPk, outPk);
        if (std::abs (shownGain) > std::abs (histGainPk)) histGainPk = shownGain;
        if (++histCounter >= histStep)
        {
            const int w = (histWrite.load (std::memory_order_relaxed) + 1) % historySize;
            histIn[w].store (histInPk, std::memory_order_relaxed);
            histOut[w].store (histOutPk, std::memory_order_relaxed);
            histGain[w].store (histGainPk, std::memory_order_relaxed);
            histWrite.store (w, std::memory_order_release);
            histCounter = 0;
            histInPk = histOutPk = histGainPk = 0.0f;
        }
    }

    if (numCh == 1) pk[1] = pk[0];
    for (int c = 0; c < 2; ++c)
        if (pk[c] > outputPeak[c].load (std::memory_order_relaxed))
            outputPeak[c].store (pk[c], std::memory_order_relaxed);
    for (int b = 0; b < numBands; ++b)
        bandGainDb[b].store (multi ? bandShown[b] : 0.0f, std::memory_order_relaxed);
}

//==============================================================================
int TransientProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String TransientProcessor::getProgramName (int i)
{
    const auto& p = factoryPresets();
    return juce::isPositiveAndBelow (i, (int) p.size()) ? juce::String (p[(size_t) i].name) : juce::String();
}

void TransientProcessor::setCurrentProgram (int i) { applyPreset (i); }

void TransientProcessor::applyPreset (int index)
{
    const auto& presets = factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    const auto& pr = presets[(size_t) index];
    for (auto* prm : getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
        {
            // UI helpers are not part of a sound
            const auto id = r->getParameterID();
            if (id == param::lookahead)
                continue;
            float v = r->getDefaultValue();
            for (auto& [pid, plain] : pr.values)
                if (id == pid)
                    v = r->convertTo0to1 (plain);
            r->beginChangeGesture();
            r->setValueNotifyingHost (v);
            r->endChangeGesture();
        }
    currentPreset = index;
}

void TransientProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("advancedOpen", advancedOpen.load(), nullptr);
    state.setProperty ("preset", currentPreset.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void TransientProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            advancedOpen = (bool) tree.getProperty ("advancedOpen", false);
            currentPreset = (int) tree.getProperty ("preset", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* TransientProcessor::createEditor()
{
    return new TransientEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TransientProcessor();
}
