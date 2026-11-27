#pragma once

#include "PluginProcessor.h"

namespace uts::ui
{
inline constexpr int designW = 760;
inline constexpr int simpleH = 392;
inline constexpr int advancedH = 590;

struct Fonts
{
    juce::Typeface::Ptr archivoExtraBold, archivoSemiBold, monoBold;
    static Fonts& get();
    juce::Font title (float px) const;
    juce::Font semi (float px) const;
    juce::Font mono (float px) const;
};

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
};

// Toggle pill bound to a bool parameter (or free-standing)
class Pill : public juce::ToggleButton
{
public:
    explicit Pill (const juce::String& label, juce::Colour onColour) : juce::ToggleButton (label), onCol (onColour) {}
    void paintButton (juce::Graphics&, bool isOver, bool isDown) override;

private:
    juce::Colour onCol;
};

// Two-way segmented switch for a choice parameter
class Segmented : public juce::Component, public juce::SettableTooltipClient
{
public:
    Segmented (juce::RangedAudioParameter&, juce::StringArray labels);
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int getIndex() const { return index; }
    std::function<void()> onChange;

private:
    juce::StringArray names;
    int index = 0;
    juce::ParameterAttachment attach;
};

class Content : public juce::Component, private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit Content (TransientProcessor&);
    ~Content() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();
    void setAdvanced (bool);
    std::function<void (bool)> onAdvancedChanged;

private:
    struct Knob
    {
        juce::String name;
        juce::Slider slider;
        juce::Label readout;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        juce::Rectangle<int> block;
        int size = 84;
        bool advanced = false;
        bool bipolar = false;
    };
    struct Toggle
    {
        std::unique_ptr<Pill> pill;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
    };

    void parameterChanged (const juce::String&, float) override;
    void setupKnob (Knob&, const char* paramId, const juce::String& name, juce::Rectangle<int> block, int size, bool advanced, const juce::String& tip);
    void setupToggle (Toggle&, const char* paramId, const juce::String& label, juce::Colour, const juce::String& tip);
    void refreshPresetBox();
    void updateBandDim();
    void drawBackground (juce::Graphics&);
    void drawDisplay (juce::Graphics&);
    void drawMeter (juce::Graphics&);
    void drawBandGains (juce::Graphics&);
    std::vector<Knob*> allKnobs();

    TransientProcessor& proc;
    LookAndFeel lnf;
    Knob attack, sustain, atkTime, susTime, mix, output;
    Knob bandAtk[uts::numBands], bandSus[uts::numBands], xLow, xHigh;
    Toggle clip, lookahead, delta, solo[uts::numBands];
    std::unique_ptr<Segmented> mode;
    juce::ComboBox presetBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    Pill advancedButton { "ADVANCED", juce::Colour (0xffff8a3d) };
    juce::HyperlinkButton link;
    bool advanced = false;
    std::atomic<bool> presetDirty { false }, ignoreParamChanges { false };
    int shownMode = -1;

    juce::Image bgCache;
    float bgCacheScale = 0.0f;
    int bgCacheH = 0;
    float outDisp[2] { 0.0f, 0.0f }, outHold = 0.0f;
    int holdCounter = 0;
    float bandDisp[uts::numBands] { 0.0f, 0.0f, 0.0f };

    std::vector<float> hIn, hOut, hGain;
    int lastRead = 0;

    const juce::Rectangle<int> displayBox { 14, 64, 732, 148 };
    const juce::Rectangle<int> meterBox { 688, 226, 52, 110 };
    const juce::Rectangle<int> advBox { 14, 398, 732, 178 };
    juce::Rectangle<int> stripBox[uts::numBands];
};
} // namespace uts::ui

class TransientEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TransientEditor (TransientProcessor&);
    ~TransientEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void updateMeters() { content.tick(); }
    uts::ui::Content& getContent() { return content; }

private:
    void timerCallback() override { updateMeters(); }
    void applyAdvanced (bool);

    TransientProcessor& proc;
    uts::ui::Content content;
    juce::ComponentBoundsConstrainer constrainer;
    juce::TooltipWindow tooltips { this, 600 };
    int designHeight = uts::ui::simpleH;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransientEditor)
};
