#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include "ShaperDSP.h"

namespace uts::param
{
// main (simple view)
inline constexpr const char* attack   = "attack";    // %, -100..100
inline constexpr const char* sustain  = "sustain";   // %, -100..100
inline constexpr const char* atkTime  = "atk_time";  // ms
inline constexpr const char* susTime  = "sus_time";  // ms
inline constexpr const char* mix      = "mix";       // %
inline constexpr const char* output   = "output";    // dB
inline constexpr const char* clip     = "clip";      // bool
// advanced
inline constexpr const char* mode      = "mode";      // Full / Multiband
inline constexpr const char* xLow      = "xover_low"; // Hz
inline constexpr const char* xHigh     = "xover_high";
inline constexpr const char* bandAtk[] = { "low_attack", "mid_attack", "high_attack" };
inline constexpr const char* bandSus[] = { "low_sustain", "mid_sustain", "high_sustain" };
inline constexpr const char* bandSolo[] = { "low_solo", "mid_solo", "high_solo" };
inline constexpr const char* lookahead = "lookahead"; // bool
inline constexpr const char* delta     = "delta";     // bool: hear only what the shaper adds / removes
}

namespace uts
{
struct Preset
{
    const char* name;
    const char* category;
    std::vector<std::pair<const char*, float>> values; // anything not listed = default
};
const std::vector<Preset>& factoryPresets();

// Display history: one point every ~5 ms
inline constexpr int historySize = 1024;
}

class TransientProcessor : public juce::AudioProcessor
{
public:
    TransientProcessor();
    ~TransientProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void applyPreset (int index);
    int getLookaheadSamples() const { return lookaheadSamples; }

    juce::AudioProcessorValueTreeState apvts;

    // --- for the editor ---
    std::atomic<float> outputPeak[2] { { 0.0f }, { 0.0f } };
    std::atomic<float> bandGainDb[uts::numBands] { { 0.0f }, { 0.0f }, { 0.0f } };
    // ring buffer of display points (written by audio thread, read by UI)
    std::atomic<float> histIn[uts::historySize], histOut[uts::historySize], histGain[uts::historySize];
    std::atomic<int> histWrite { 0 };

    // editor UI state, saved with the project
    std::atomic<bool> advancedOpen { false };
    std::atomic<int> currentPreset { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void updateLatency (bool on);

    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pSustain = nullptr;
    std::atomic<float>* pAtkTime = nullptr;
    std::atomic<float>* pSusTime = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pClip = nullptr;
    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pXLow = nullptr;
    std::atomic<float>* pXHigh = nullptr;
    std::atomic<float>* pBandAtk[uts::numBands] {};
    std::atomic<float>* pBandSus[uts::numBands] {};
    std::atomic<float>* pSolo[uts::numBands] {};
    std::atomic<float>* pLookahead = nullptr;
    std::atomic<float>* pDelta = nullptr;

    double sr = 44100.0;
    uts::Shaper fullShaper, bandShaper[uts::numBands];
    uts::Delay delay[2], bandDelay[uts::numBands][2];
    juce::dsp::LinkwitzRileyFilter<float> lp1, hp1, lp2, hp2, ap2;
    int lookaheadSamples = 0, maxLookahead = 0;
    bool lastLookahead = false;

    juce::SmoothedValue<float> mixS, outS;

    // display decimation
    int histCounter = 0, histStep = 220;
    float histInPk = 0.0f, histOutPk = 0.0f, histGainPk = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransientProcessor)
};
