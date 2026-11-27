// Offline checks for Ultimate Transient (no DAW needed).
// Usage: processor_test [snapshot-prefix]
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>
#include <random>

using namespace uts;

static void setParam (TransientProcessor& p, const char* id, float plain)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

static juce::AudioBuffer<float> run (TransientProcessor& p, const std::vector<float>& l, const std::vector<float>& r, int block, bool randomBlocks = false)
{
    juce::AudioBuffer<float> out (2, (int) l.size()), buf (2, 4096);
    juce::MidiBuffer midi;
    std::mt19937 rng (11);
    for (int pos = 0; pos < (int) l.size();)
    {
        const int want = randomBlocks ? 1 + (int) (rng() % (unsigned) block) : block;
        const int n = juce::jmin (want, (int) l.size() - pos);
        buf.setSize (2, n, false, false, true);
        for (int i = 0; i < n; ++i) { buf.setSample (0, i, l[(size_t) (pos + i)]); buf.setSample (1, i, r[(size_t) (pos + i)]); }
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, pos, buf, c, 0, n);
        pos += n;
    }
    return out;
}

static double rmsDb (const float* x, int a, int b)
{
    double s = 0.0;
    for (int i = a; i < b; ++i) s += (double) x[i] * x[i];
    return 10.0 * std::log10 (s / juce::jmax (1, b - a) + 1e-20);
}

static double peakDb (const float* x, int a, int b)
{
    float m = 0.0f;
    for (int i = a; i < b; ++i) m = juce::jmax (m, std::abs (x[i]));
    return 20.0 * std::log10 (m + 1e-12);
}

// House-style kick: pitch-dropping sine with a sharp click, 4 hits per 2 s
static std::vector<float> kicks (double fs, float level)
{
    std::vector<float> v ((size_t) (fs * 2.0), 0.0f);
    for (int hit = 0; hit < 4; ++hit)
    {
        const int start = (int) (hit * 0.5 * fs);
        double ph = 0.0;
        for (int i = 0; i < (int) (0.45 * fs); ++i)
        {
            const double t = i / fs;
            const double f = 50.0 + 150.0 * std::exp (-t * 40.0);
            ph += juce::MathConstants<double>::twoPi * f / fs;
            const double env = std::exp (-t * 6.0);
            v[(size_t) (start + i)] = level * (float) (env * std::sin (ph));
        }
    }
    return v;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    int failures = 0;
    const double fs = 44100.0;
    std::mt19937 rng (3);
    std::normal_distribution<float> nd (0.0f, 0.2f);
    std::vector<float> noise ((size_t) fs * 2);
    for (auto& s : noise) s = nd (rng);

    // 1) neutral settings, full band: bit-exact pass-through
    {
        TransientProcessor p;
        p.setPlayConfigDetails (2, 2, fs, 512);
        p.prepareToPlay (fs, 512);
        auto out = run (p, noise, noise, 512);
        double err = 0.0;
        for (int i = 0; i < out.getNumSamples(); ++i)
            err = juce::jmax (err, (double) std::abs (out.getSample (0, i) - noise[(size_t) i]));
        std::printf ("[neutral]   full band max error %.3g\n", err);
        if (err > 1e-7) ++failures;
    }

    // 2) neutral multiband: crossovers sum flat (same level)
    {
        TransientProcessor p;
        p.setPlayConfigDetails (2, 2, fs, 512);
        setParam (p, param::mode, 1.0f);
        p.prepareToPlay (fs, 512);
        auto out = run (p, noise, noise, 512);
        const double d = rmsDb (out.getReadPointer (0), 4410, out.getNumSamples()) - rmsDb (noise.data(), 4410, (int) noise.size());
        std::printf ("[neutral]   multiband level change %.3f dB\n", d);
        if (std::abs (d) > 0.1) ++failures;
    }

    // 3) attack / sustain do what they say, at two input levels (level-independent)
    for (float level : { 0.9f, 0.09f })
    {
        const auto k = kicks (fs, level);
        const float* dry = k.data();
        const int hit = (int) (0.5 * fs); // measure the 2nd hit
        auto measure = [&] (float atk, float sus, double& punch, double& tail)
        {
            TransientProcessor p;
            p.setPlayConfigDetails (2, 2, fs, 256);
            setParam (p, param::attack, atk);
            setParam (p, param::sustain, sus);
            p.prepareToPlay (fs, 256);
            auto out = run (p, k, k, 256);
            const float* y = out.getReadPointer (0);
            punch = peakDb (y, hit, hit + (int) (0.006 * fs)) - peakDb (dry, hit, hit + (int) (0.006 * fs));
            tail = rmsDb (y, hit + (int) (0.15 * fs), hit + (int) (0.4 * fs)) - rmsDb (dry, hit + (int) (0.15 * fs), hit + (int) (0.4 * fs));
        };
        double pA, tA, pS, tS, pSp, tSp, pAn, tAn;
        measure (100.0f, 0.0f, pA, tA);
        measure (0.0f, -100.0f, pS, tS);
        measure (0.0f, 100.0f, pSp, tSp);
        measure (-100.0f, 0.0f, pAn, tAn);
        std::printf ("[kick %4.2f] attack+100: punch %+5.1f dB, tail %+5.1f dB | attack-100: punch %+5.1f dB\n", level, pA, tA, pAn);
        std::printf ("[kick %4.2f] sustain-100: punch %+5.1f dB, tail %+5.1f dB | sustain+100: tail %+5.1f dB\n", level, pS, tS, tSp);
        if (pA < 4.0 || std::abs (tA) > 1.5) ++failures;
        if (pAn > -4.0) ++failures;
        if (tS > -6.0 || std::abs (pS) > 2.0) ++failures;
        if (tSp < 4.0) ++failures;
    }

    // 4) lookahead: reported latency matches the real delay
    {
        TransientProcessor p;
        p.setPlayConfigDetails (2, 2, fs, 512);
        setParam (p, param::lookahead, 1.0f);
        p.prepareToPlay (fs, 512);
        std::vector<float> imp (4096, 0.0f);
        imp[100] = 1.0f;
        auto out = run (p, imp, imp, 512);
        int at = -1;
        for (int i = 0; i < out.getNumSamples(); ++i)
            if (std::abs (out.getSample (0, i)) > 0.5f) { at = i; break; }
        std::printf ("[lookahead] latency %d, impulse moved by %d\n", p.getLatencySamples(), at - 100);
        if (at - 100 != p.getLatencySamples() || p.getLatencySamples() <= 0) ++failures;
    }

    // 5) delta with neutral settings = silence; clip keeps peaks under 0 dBFS
    {
        TransientProcessor p;
        p.setPlayConfigDetails (2, 2, fs, 512);
        setParam (p, param::delta, 1.0f);
        p.prepareToPlay (fs, 512);
        auto out = run (p, noise, noise, 512);
        const double pk = peakDb (out.getReadPointer (0), 0, out.getNumSamples());
        std::printf ("[delta]     neutral delta peak %.1f dB\n", pk);
        if (pk > -120.0) ++failures;

        TransientProcessor q;
        q.setPlayConfigDetails (2, 2, fs, 512);
        setParam (q, param::clip, 1.0f);
        setParam (q, param::attack, 100.0f);
        setParam (q, param::output, 12.0f);
        q.prepareToPlay (fs, 512);
        const auto k = kicks (fs, 0.9f);
        auto o2 = run (q, k, k, 512);
        const double pk2 = peakDb (o2.getReadPointer (0), 0, o2.getNumSamples());
        std::printf ("[clip]      +12 dB, attack +100 -> peak %.2f dBFS\n", pk2);
        if (pk2 > 0.0) ++failures;
    }

    // 6) every preset + random automation + random block sizes + mono stay finite
    {
        const int np = (int) factoryPresets().size();
        bool finite = true;
        for (int pr = 0; pr < np; ++pr)
        {
            TransientProcessor p;
            p.setPlayConfigDetails (2, 2, fs, 1024);
            p.prepareToPlay (fs, 1024);
            p.applyPreset (pr);
            setParam (p, param::lookahead, (float) (pr % 2));
            auto out = run (p, noise, noise, 700, true);
            for (int i = 0; i < out.getNumSamples(); ++i) finite &= std::isfinite (out.getSample (0, i)) && std::abs (out.getSample (0, i)) < 50.0f;
        }
        TransientProcessor m;
        m.setPlayConfigDetails (1, 1, fs, 512);
        m.prepareToPlay (fs, 512);
        juce::AudioBuffer<float> buf (1, 512);
        juce::MidiBuffer midi;
        std::uniform_real_distribution<float> u (0.0f, 1.0f);
        for (int b = 0; b < 400; ++b)
        {
            for (auto* prm : m.getParameters()) prm->setValue (u (rng));
            for (int i = 0; i < 512; ++i) buf.setSample (0, i, nd (rng));
            m.processBlock (buf, midi);
            for (int i = 0; i < 512; ++i) finite &= std::isfinite (buf.getSample (0, i));
        }
        std::printf ("[stress]    %d presets + random automation, finite=%d\n", np, (int) finite);
        if (! finite) ++failures;
    }

    // 7) state round trip
    {
        TransientProcessor a, b;
        a.applyPreset (3);
        a.advancedOpen = true;
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const bool ok = b.currentPreset.load() == 3 && b.advancedOpen.load()
                        && std::abs (b.apvts.getRawParameterValue (param::xLow)->load() - 120.0f) < 0.01f;
        std::printf ("[state]     round trip ok=%d\n", (int) ok);
        if (! ok) ++failures;
    }

    if (argc > 1)
    {
        for (int adv = 0; adv < 2; ++adv)
        {
            TransientProcessor p;
            p.setPlayConfigDetails (2, 2, fs, 512);
            p.advancedOpen = adv == 1;
            p.prepareToPlay (fs, 512);
            p.applyPreset (adv ? 1 : 11);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            auto* te = dynamic_cast<TransientEditor*> (ed.get());
            const auto k = kicks (fs, 0.7f);
            std::vector<float> loop;
            for (int r = 0; r < 2; ++r) loop.insert (loop.end(), k.begin(), k.end());
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            for (int pos = 0; pos + 512 <= (int) loop.size(); pos += 512)
            {
                for (int i = 0; i < 512; ++i) { buf.setSample (0, i, loop[(size_t) (pos + i)]); buf.setSample (1, i, loop[(size_t) (pos + i)]); }
                p.processBlock (buf, midi);
                te->updateMeters();
            }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.6f);
            juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1]) + (adv ? "-advanced.png" : "-simple.png")));
            out.deleteFile();
            juce::FileOutputStream os (out);
            juce::PNGImageFormat().writeImageToStream (img, os);
        }
    }

    std::printf (failures == 0 ? "ALL PASSED\n" : "%d FAILED\n", failures);
    return failures;
}
