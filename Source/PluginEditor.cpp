#include "PluginEditor.h"
#include "BinaryData.h"

namespace uts::ui
{
namespace col
{
const juce::Colour bg (0xff0f0b17);
const juce::Colour text (0xffeee8f6);
const juce::Colour title (0xfff4effa);
const juce::Colour sub (0xffb9a6d6);
const juce::Colour accent (0xffff8a3d);   // orange: main shaping
const juce::Colour accent2 (0xffffc15e);  // amber: pointer / readouts
const juce::Colour cut (0xffff4d7a);      // pink: reduction
const juce::Colour gain (0xff52d8ff);     // cyan: gain curve
const juce::Colour knob (0xff2b2338);
const juce::Colour red (0xffff3b30);
const juce::Colour meterLo (0xffff8a3d);
const juce::Colour meterMid (0xffffc15e);
const juce::Colour band[uts::numBands] { juce::Colour (0xffff8a3d), juce::Colour (0xffd36bff), juce::Colour (0xff52d8ff) };
} // namespace col

static const juce::String kInstagram = "https://www.instagram.com/mikita_laurenau/";
static const char* kTitle = "Ultimate Transient";

//==============================================================================
Fonts& Fonts::get()
{
    static Fonts f = []
    {
        Fonts r;
        r.archivoExtraBold = juce::Typeface::createSystemTypefaceFor (BinaryData::ArchivoExtraBold_ttf, BinaryData::ArchivoExtraBold_ttfSize);
        r.archivoSemiBold  = juce::Typeface::createSystemTypefaceFor (BinaryData::ArchivoSemiBold_ttf, BinaryData::ArchivoSemiBold_ttfSize);
        r.monoBold         = juce::Typeface::createSystemTypefaceFor (BinaryData::JetBrainsMonoBold_ttf, BinaryData::JetBrainsMonoBold_ttfSize);
        return r;
    }();
    return f;
}

juce::Font Fonts::title (float px) const { return juce::Font (juce::FontOptions (archivoExtraBold).withPointHeight (px)); }
juce::Font Fonts::semi (float px) const  { return juce::Font (juce::FontOptions (archivoSemiBold).withPointHeight (px)); }
juce::Font Fonts::mono (float px) const  { return juce::Font (juce::FontOptions (monoBold).withPointHeight (px)); }

static float textWidth (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }

static void glassBox (juce::Graphics& g, juce::Rectangle<float> r, float radius, float fillAlpha, float strokeAlpha)
{
    g.setColour (juce::Colours::white.withAlpha (fillAlpha));
    g.fillRoundedRectangle (r, radius);
    g.setColour (juce::Colours::white.withAlpha (strokeAlpha));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
}

static void readoutBox (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (r, radius);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
}

//==============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (juce::Label::textColourId, col::accent2);
    setColour (juce::Label::textWhenEditingColourId, col::accent2);
    setColour (juce::Label::backgroundWhenEditingColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::outlineWhenEditingColourId, juce::Colours::transparentBlack);
    setColour (juce::TextEditor::textColourId, col::accent2);
    setColour (juce::TextEditor::highlightColourId, col::accent.withAlpha (0.45f));
    setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour (juce::CaretComponent::caretColourId, col::accent2);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff1d1628));
    setColour (juce::TooltipWindow::textColourId, col::text);
    setColour (juce::TooltipWindow::outlineColourId, juce::Colours::white.withAlpha (0.12f));
    setColour (juce::ComboBox::textColourId, col::text);
    setColour (juce::ComboBox::arrowColourId, col::accent2);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1a1424));
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::headerTextColourId, col::sub);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.85f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::bg);
    setColour (juce::TextButton::buttonColourId, juce::Colours::white.withAlpha (0.08f));
    setColour (juce::TextButton::buttonOnColourId, juce::Colours::white.withAlpha (0.16f));
    setColour (juce::TextButton::textColourOffId, col::accent2);
    setColour (juce::TextButton::textColourOnId, col::accent2);
    setColour (juce::ComboBox::outlineColourId, juce::Colours::white.withAlpha (0.14f));
}

void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                    float startAngle, float endAngle, juce::Slider& s)
{
    const float sc = (float) juce::jmin (w, h) / 84.0f;
    const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const juce::PathStrokeType stroke (4.0f * sc, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const auto arcCol = s.getProperties().contains ("colour")
                            ? juce::Colour ((juce::uint32) (juce::int64) s.getProperties()["colour"]) : col::accent;

    juce::Path track;
    track.addCentredArc (cx, cy, 38.0f * sc, 38.0f * sc, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.strokePath (track, stroke);

    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path value;
        value.addCentredArc (cx, cy, 38.0f * sc, 38.0f * sc, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (bipolar && angle < from ? col::cut : arcCol);
        g.strokePath (value, stroke);
    }
    if (bipolar)
    {
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillEllipse (cx - 1.6f * sc, cy - 45.5f * sc, 3.2f * sc, 3.2f * sc);
    }

    const float r = 28.0f * sc;
    juce::ColourGradient body (col::knob.brighter (0.25f), cx, cy - r, col::knob.darker (0.3f), cx, cy + r, false);
    g.setGradientFill (body);
    g.fillEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.drawEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r, 1.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f * sc, -22.0f * sc, 3.0f * sc, 14.0f * sc, 1.5f * sc);
    g.setColour (col::accent2);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void LookAndFeel::drawLabel (juce::Graphics& g, juce::Label& l)
{
    if (l.isBeingEdited())
        return;
    g.setColour (l.findColour (juce::Label::textColourId));
    g.setFont (l.getFont());
    g.drawFittedText (l.getText(), l.getLocalBounds(), juce::Justification::centred, 1, 1.0f);
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colours::black.withAlpha (box.isMouseOver (true) ? 0.5f : 0.4f));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawRoundedRectangle (r, 8.0f, 1.0f);

    juce::Path arrow;
    const float ax = (float) w - 16.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (col::accent2);
    g.fillPath (arrow);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox&) { return Fonts::get().semi (12.0f); }

void LookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
    label.setColour (juce::Label::textColourId, col::text);
}

juce::Font LookAndFeel::getPopupMenuFont() { return Fonts::get().semi (14.0f); }

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int, int)
{
    g.fillAll (findColour (juce::PopupMenu::backgroundColourId));
}

//==============================================================================
void Pill::paintButton (juce::Graphics& g, bool isOver, bool)
{
    const auto on = getToggleState();
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float rad = r.getHeight() * 0.5f;

    g.setColour (on ? onCol : juce::Colours::white.withAlpha (isOver ? 0.12f : 0.08f));
    g.fillRoundedRectangle (r, rad);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawRoundedRectangle (r, rad, 1.0f);

    const auto font = Fonts::get().title (11.0f).withExtraKerningFactor (0.04f);
    const bool small = r.getWidth() < 44.0f;
    if (small)
    {
        g.setColour (on ? col::bg : col::text);
        g.setFont (font);
        g.drawText (getButtonText(), r, juce::Justification::centred, false);
        return;
    }
    const float ledX = r.getX() + 10.0f, cy = r.getCentreY();
    g.setColour (on ? col::bg.withAlpha (0.85f) : juce::Colours::white.withAlpha (0.25f));
    g.fillEllipse (ledX, cy - 3.0f, 6.0f, 6.0f);

    g.setColour (on ? col::bg : col::text);
    g.setFont (font);
    g.drawFittedText (getButtonText(), juce::Rectangle<float> (ledX + 10.0f, r.getY(), r.getRight() - ledX - 14.0f, r.getHeight()).toNearestInt(),
                      juce::Justification::centred, 1, 0.8f);
}

//==============================================================================
Segmented::Segmented (juce::RangedAudioParameter& p, juce::StringArray labels)
    : names (std::move (labels)),
      attach (p, [this] (float v) { index = juce::roundToInt (v); repaint(); if (onChange) onChange(); })
{
    attach.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Segmented::paint (juce::Graphics& g)
{
    const int n = names.size();
    const float gap = 5.0f;
    const float h = ((float) getHeight() - gap * (float) (n - 1)) / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const juce::Rectangle<float> r (0.5f, 0.5f + (float) i * (h + gap), (float) getWidth() - 1.0f, h - 1.0f);
        const bool sel = i == index;
        g.setColour (sel ? col::accent : juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        g.setColour (sel ? col::bg : col::text);
        g.setFont (Fonts::get().title (11.0f).withExtraKerningFactor (0.04f));
        g.drawText (names[i], r, juce::Justification::centred, false);
    }
}

void Segmented::mouseUp (const juce::MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition()))
        return;
    const int n = names.size();
    const float h = (float) getHeight() / (float) n;
    attach.setValueAsCompleteGesture ((float) juce::jlimit (0, n - 1, (int) ((float) e.y / h)));
}

//==============================================================================
Content::Content (TransientProcessor& p)
    : proc (p), link ("created by mikita_laurenau", juce::URL (kInstagram))
{
    using namespace uts::param;
    hIn.assign (historySize, 0.0f);
    hOut.assign (historySize, 0.0f);
    hGain.assign (historySize, 0.0f);
    lastRead = proc.histWrite.load();

    // ---- main row (simple view)
    setupKnob (attack,  param::attack,  "Attack",  { 14, 226, 124, 150 }, 104, false,
               "Right = more punch on every hit. Left = softer, rounder hits");
    setupKnob (sustain, param::sustain, "Sustain", { 144, 226, 124, 150 }, 104, false,
               "Right = longer tails and more room. Left = shorter, drier, tighter");
    setupKnob (atkTime, param::atkTime, "Attack Time", { 290, 226, 92, 150 }, 84, false,
               "How long the punch lasts: short = click, long = thick body");
    setupKnob (susTime, param::susTime, "Sustain Time", { 386, 226, 92, 150 }, 84, false,
               "How long the tail is treated as tail");
    setupKnob (mix,     param::mix,     "Mix",     { 492, 226, 92, 150 }, 84, false, "Parallel blend with the dry signal");
    setupKnob (output,  param::output,  "Output",  { 588, 226, 92, 150 }, 84, false, "Output level");
    attack.bipolar = sustain.bipolar = true;

    setupToggle (clip, param::clip, "CLIP", col::accent, "Soft clipper at 0 dBFS: catches the extra peaks from Attack");

    // ---- advanced panel
    const char* bandNames[] = { "Low", "Mid", "High" };
    for (int b = 0; b < numBands; ++b)
    {
        stripBox[b] = { 168 + b * 158, 408, 150, 158 };
        const auto s = stripBox[b];
        setupKnob (bandAtk[b], param::bandAtk[b], "Attack", { s.getX() + 6, s.getY() + 26, 68, 112 }, 62, true,
                   juce::String (bandNames[b]) + " band attack, added on top of the main Attack");
        setupKnob (bandSus[b], param::bandSus[b], "Sustain", { s.getX() + 76, s.getY() + 26, 68, 112 }, 62, true,
                   juce::String (bandNames[b]) + " band sustain, added on top of the main Sustain");
        bandAtk[b].bipolar = bandSus[b].bipolar = true;
        for (auto* k : { &bandAtk[b], &bandSus[b] })
            k->slider.getProperties().set ("colour", (juce::int64) col::band[b].getARGB());
        setupToggle (solo[b], param::bandSolo[b], "S", col::band[b], "Solo this band");
    }
    setupKnob (xLow,  param::xLow,  "Low / Mid", { 642, 404, 96, 86 }, 46, true, "Crossover between Low and Mid");
    setupKnob (xHigh, param::xHigh, "Mid / High", { 642, 490, 96, 86 }, 46, true, "Crossover between Mid and High");

    mode = std::make_unique<Segmented> (*proc.apvts.getParameter (param::mode), juce::StringArray { "FULL", "MULTIBAND" });
    mode->setTooltip ("FULL: one shaper for the whole sound. MULTIBAND: separate Low / Mid / High (e.g. punch the kick, tame the hats)");
    mode->onChange = [this] { updateBandDim(); };
    addChildComponent (*mode);

    setupToggle (lookahead, param::lookahead, "LOOKAHEAD", col::accent2, "1.5 ms lookahead: catches the very first sample of every hit (adds latency)");
    setupToggle (delta, param::delta, "DELTA", col::gain, "Listen only to what the shaper adds or removes");

    // ---- header
    presetBox.setLookAndFeel (&lnf);
    presetBox.setTooltip ("Factory presets for house");
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id <= 0) return;
        ignoreParamChanges = true;
        proc.applyPreset (id - 1);
        ignoreParamChanges = false;
        presetDirty = false;
        refreshPresetBox();
    };
    addAndMakeVisible (presetBox);
    for (auto* b : { &prevPreset, &nextPreset })
    {
        b->setLookAndFeel (&lnf);
        addAndMakeVisible (*b);
    }
    prevPreset.onClick = [this]
    {
        const int n = (int) factoryPresets().size();
        presetBox.setSelectedId ((proc.currentPreset.load() - 1 + n) % n + 1, juce::sendNotificationSync);
    };
    nextPreset.onClick = [this]
    {
        const int n = (int) factoryPresets().size();
        presetBox.setSelectedId ((proc.currentPreset.load() + 1) % n + 1, juce::sendNotificationSync);
    };
    refreshPresetBox();

    advancedButton.setClickingTogglesState (false);
    advancedButton.setTooltip ("Show multiband, lookahead and delta");
    advancedButton.onClick = [this] { setAdvanced (! advanced); if (onAdvancedChanged) onAdvancedChanged (advanced); };
    addAndMakeVisible (advancedButton);

    link.setFont (Fonts::get().semi (10.0f), false, juce::Justification::centredLeft);
    link.setColour (juce::HyperlinkButton::textColourId, col::sub);
    link.setTooltip (kInstagram);
    addAndMakeVisible (link);

    for (auto* prm : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            proc.apvts.addParameterListener (r->getParameterID(), this);

    for (auto* k : allKnobs())
        k->slider.getProperties().set ("bipolar", k->bipolar);

    setAdvanced (proc.advancedOpen.load());
    updateBandDim();
}

Content::~Content()
{
    for (auto* prm : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (prm))
            proc.apvts.removeParameterListener (r->getParameterID(), this);
    for (auto* k : allKnobs())
    {
        k->slider.setLookAndFeel (nullptr);
        k->readout.setLookAndFeel (nullptr);
    }
    presetBox.setLookAndFeel (nullptr);
    prevPreset.setLookAndFeel (nullptr);
    nextPreset.setLookAndFeel (nullptr);
}

std::vector<Content::Knob*> Content::allKnobs()
{
    std::vector<Knob*> v { &attack, &sustain, &atkTime, &susTime, &mix, &output, &xLow, &xHigh };
    for (int b = 0; b < numBands; ++b)
    {
        v.push_back (&bandAtk[b]);
        v.push_back (&bandSus[b]);
    }
    return v;
}

void Content::parameterChanged (const juce::String& id, float)
{
    if (! ignoreParamChanges && id != param::lookahead && id != param::delta
        && ! id.endsWith ("_solo"))
        presetDirty = true;
}

void Content::refreshPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& presets = factoryPresets();
    juce::String lastCat = "-";
    for (int i = 0; i < (int) presets.size(); ++i)
    {
        const juce::String cat (presets[(size_t) i].category);
        if (cat != lastCat)
        {
            if (cat.isNotEmpty())
                presetBox.addSectionHeading (cat);
            lastCat = cat;
        }
        presetBox.addItem (presets[(size_t) i].name, i + 1);
    }
    const int cur = proc.currentPreset.load();
    presetBox.setSelectedId (cur + 1, juce::dontSendNotification);
    if (presetDirty.load())
        presetBox.setText (juce::String (presets[(size_t) juce::jlimit (0, (int) presets.size() - 1, cur)].name) + " *", juce::dontSendNotification);
}

void Content::setupToggle (Toggle& t, const char* paramId, const juce::String& label, juce::Colour c, const juce::String& tip)
{
    t.pill = std::make_unique<Pill> (label, c);
    t.pill->setTooltip (tip);
    addAndMakeVisible (*t.pill);
    t.attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, paramId, *t.pill);
}

void Content::setupKnob (Knob& k, const char* paramId, const juce::String& name, juce::Rectangle<int> block, int size,
                         bool isAdvanced, const juce::String& tip)
{
    k.name = name;
    k.block = block;
    k.size = size;
    k.advanced = isAdvanced;

    auto& s = k.slider;
    s.setLookAndFeel (&lnf);
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    s.setMouseDragSensitivity (220);
    s.setTooltip (tip);
    addAndMakeVisible (s);
    k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, s);

    if (auto* prm = proc.apvts.getParameter (paramId))
        s.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));

    auto& r = k.readout;
    r.setLookAndFeel (&lnf);
    r.setFont (Fonts::get().mono (size >= 60 ? 12.0f : 10.5f));
    r.setJustificationType (juce::Justification::centred);
    r.setEditable (false, true, false);
    r.setTooltip ("Double-click to type a value");
    r.setText (s.getTextFromValue (s.getValue()), juce::dontSendNotification);
    r.onTextChange = [&k] { k.slider.setValue (k.slider.getValueFromText (k.readout.getText()), juce::sendNotificationSync); };
    r.onEditorShow = [&r]
    {
        if (auto* ed = r.getCurrentTextEditor())
        {
            ed->setJustification (juce::Justification::centred);
            ed->setFont (Fonts::get().mono (12.0f));
            ed->setText (r.getText().retainCharacters ("-+.0123456789kK"), false);
            ed->selectAll();
        }
    };
    addAndMakeVisible (r);

    s.onValueChange = [&k] { k.readout.setText (k.slider.getTextFromValue (k.slider.getValue()), juce::dontSendNotification); };
}

void Content::setAdvanced (bool on)
{
    advanced = on;
    proc.advancedOpen = on;
    advancedButton.setToggleState (on, juce::dontSendNotification);
    for (auto* k : allKnobs())
        if (k->advanced)
        {
            k->slider.setVisible (on);
            k->readout.setVisible (on);
        }
    for (auto& t : solo)
        t.pill->setVisible (on);
    lookahead.pill->setVisible (on);
    delta.pill->setVisible (on);
    mode->setVisible (on);
    setSize (designW, on ? advancedH : simpleH);
    repaint();
}

void Content::updateBandDim()
{
    const bool multi = mode->getIndex() == 1;
    shownMode = mode->getIndex();
    for (int b = 0; b < numBands; ++b)
    {
        for (auto* c : std::initializer_list<juce::Component*> { &bandAtk[b].slider, &bandAtk[b].readout, &bandSus[b].slider, &bandSus[b].readout, solo[b].pill.get() })
            c->setAlpha (multi ? 1.0f : 0.35f);
    }
    for (auto* c : std::initializer_list<juce::Component*> { &xLow.slider, &xLow.readout, &xHigh.slider, &xHigh.readout })
        c->setAlpha (multi ? 1.0f : 0.35f);
    bgCache = {}; // band panel text depends on the mode
    repaint();
}

void Content::resized()
{
    for (auto* k : allKnobs())
    {
        const auto b = k->block;
        const int readH = k->size >= 60 ? 23 : 19;
        const int top = b.getY() + 17, bottom = b.getBottom() - readH - 2;
        const int ky = top + juce::jmax (0, (bottom - top - k->size) / 2);
        k->slider.setBounds (b.getCentreX() - k->size / 2, ky, k->size, k->size);
        const int rw = juce::jmin (b.getWidth() - 8, 84);
        k->readout.setBounds (b.getCentreX() - rw / 2, b.getBottom() - readH, rw, readH);
    }

    clip.pill->setBounds (meterBox.getX(), 353, meterBox.getWidth(), 23);

    mode->setBounds (26, 428, 130, 54);
    lookahead.pill->setBounds (26, 494, 130, 24);
    delta.pill->setBounds (26, 526, 130, 24);
    for (int b = 0; b < numBands; ++b)
        solo[b].pill->setBounds (stripBox[b].getRight() - 34, stripBox[b].getY() + 5, 26, 20);

    prevPreset.setBounds (392, 22, 24, 24);
    presetBox.setBounds (420, 20, 180, 28);
    nextPreset.setBounds (604, 22, 24, 24);
    advancedButton.setBounds (634, 21, 104, 26);

    const auto titleW = textWidth (Fonts::get().title (22.0f).withExtraKerningFactor (-0.015f), kTitle);
    const auto linkW = textWidth (Fonts::get().semi (10.0f), link.getButtonText());
    link.setBounds ((int) (28.0f + titleW + 9.0f), 27, (int) std::ceil (linkW) + 4, 17);
}

//==============================================================================
static void softBlob (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float a0, float a1, float mid, float blur)
{
    r = r.expanded (blur * 0.6f);
    const float rx = r.getWidth() * 0.5f, ry = r.getHeight() * 0.5f;
    juce::ColourGradient grad (c.withAlpha (a0), r.getCentreX(), r.getCentreY(),
                               c.withAlpha (0.0f), r.getCentreX() + rx, r.getCentreY(), true);
    grad.addColour (mid, c.withAlpha (a1));
    grad.addColour (0.85, c.withAlpha (a1 * 0.25f));

    juce::Graphics::ScopedSaveState ss (g);
    g.addTransform (juce::AffineTransform::scale (1.0f, ry / rx, r.getCentreX(), r.getCentreY()));
    g.setGradientFill (grad);
    g.fillEllipse (r.getCentreX() - rx, r.getCentreY() - rx, 2.0f * rx, 2.0f * rx);
}

static void blobs (juce::Graphics& g, int h)
{
    softBlob (g, { 40.0f, 40.0f, 340.0f, 220.0f }, juce::Colour (0xff6a2bd6), 0.42f, 0.16f, 0.55f, 22.0f);
    softBlob (g, { 300.0f, 170.0f, 300.0f, 210.0f }, juce::Colour (0xffff8a3d), 0.20f, 0.08f, 0.55f, 20.0f);
    softBlob (g, { 200.0f, -30.0f, 280.0f, 160.0f }, juce::Colour (0xff3a1d7a), 0.45f, 0.15f, 0.60f, 24.0f);
    softBlob (g, { 0.0f, 250.0f, 300.0f, 170.0f }, juce::Colour (0xffd3366b), 0.22f, 0.09f, 0.60f, 24.0f);
    softBlob (g, { 500.0f, 30.0f, 270.0f, 190.0f }, juce::Colour (0xff6a2bd6), 0.30f, 0.12f, 0.55f, 22.0f);
    if (h > simpleH)
    {
        softBlob (g, { 120.0f, 400.0f, 340.0f, 200.0f }, juce::Colour (0xff6a2bd6), 0.32f, 0.12f, 0.55f, 22.0f);
        softBlob (g, { 460.0f, 420.0f, 300.0f, 180.0f }, juce::Colour (0xffff8a3d), 0.16f, 0.06f, 0.55f, 22.0f);
    }
}

void Content::drawBackground (juce::Graphics& g)
{
    const int h = getHeight();
    g.fillAll (col::bg);
    blobs (g, h);

    // header glass
    const juce::Rectangle<float> header (14.0f, 14.0f, 732.0f, 40.0f);
    juce::Path hp;
    hp.addRoundedRectangle (header, 14.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 18, { 0, 6 }).drawForPath (g, hp);
    g.setColour (col::bg);
    g.fillPath (hp);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (hp);
        blobs (g, h);
    }
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.fillPath (hp);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.strokePath (hp, juce::PathStrokeType (1.0f));

    g.setColour (col::title);
    g.setFont (Fonts::get().title (22.0f).withExtraKerningFactor (-0.015f));
    g.drawText (kTitle, juce::Rectangle<float> (28.0f, 14.0f, 300.0f, 40.0f), juce::Justification::centredLeft, false);

    glassBox (g, displayBox.toFloat(), 12.0f, 0.05f, 0.12f);

    // group frames: shaping | output
    glassBox (g, { 8.0f, 220.0f, 478.0f, 162.0f }, 14.0f, 0.025f, 0.07f);
    glassBox (g, { 488.0f, 220.0f, 264.0f, 162.0f }, 14.0f, 0.025f, 0.07f);

    auto drawKnobFrame = [&g] (const Knob& k)
    {
        const auto b = k.block.toFloat();
        const bool small = k.size < 60;
        g.setColour (col::text);
        g.setFont (Fonts::get().title (small ? 11.0f : 13.0f).withExtraKerningFactor (-0.01f));
        g.drawText (k.name, juce::Rectangle<float> (b.getX() - 6.0f, b.getY(), b.getWidth() + 12.0f, 16.0f), juce::Justification::centred, false);
        const float readH = k.size >= 60 ? 23.0f : 19.0f;
        const float rw = juce::jmin (b.getWidth() - 8.0f, 84.0f);
        readoutBox (g, { b.getCentreX() - rw * 0.5f, b.getBottom() - readH, rw, readH }, 7.0f);
    };
    for (auto* k : allKnobs())
        if (! k->advanced)
            drawKnobFrame (*k);

    // meter frame
    const auto m = meterBox.toFloat();
    g.setColour (col::text);
    g.setFont (Fonts::get().title (10.0f));
    g.drawText ("OUT", juce::Rectangle<float> (m.getX(), m.getY(), m.getWidth(), 13.0f), juce::Justification::centred, false);
    for (int c = 0; c < 2; ++c)
    {
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle ({ m.getCentreX() - 10.0f + (float) c * 12.0f, m.getY() + 17.0f, 8.0f, 70.0f }, 4.0f);
    }
    readoutBox (g, { m.getX(), m.getBottom() - 19.0f, m.getWidth(), 19.0f }, 5.0f);

    if (! advanced)
    {
        g.setColour (col::sub.withAlpha (0.65f));
        g.setFont (Fonts::get().semi (9.5f));
        g.drawText (juce::String::fromUTF8 ("Double-click a knob to reset  \xc2\xb7  double-click a value to type it  \xc2\xb7  ADVANCED for multiband"),
                    juce::Rectangle<float> (14.0f, 378.0f, 732.0f, 12.0f), juce::Justification::centred, false);
        return;
    }

    // ---- advanced panel
    juce::Path ap;
    ap.addRoundedRectangle (advBox.toFloat(), 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.fillPath (ap);
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.strokePath (ap, juce::PathStrokeType (1.0f));

    g.setColour (col::text);
    g.setFont (Fonts::get().title (13.0f));
    g.drawText ("Mode", juce::Rectangle<float> (26.0f, 406.0f, 130.0f, 16.0f), juce::Justification::centred, false);

    const bool multi = mode->getIndex() == 1;
    const char* bandNames[] = { "LOW", "MID", "HIGH" };
    const char* bandHints[] = { "kick \xc2\xb7 bass", "clap \xc2\xb7 snare", "hats \xc2\xb7 air" };
    for (int b = 0; b < numBands; ++b)
    {
        const auto s = stripBox[b].toFloat();
        glassBox (g, s, 12.0f, multi ? 0.05f : 0.02f, 0.11f);
        g.setColour (col::band[b].withAlpha (multi ? 1.0f : 0.4f));
        g.fillRoundedRectangle (s.getX() + 10.0f, s.getY() + 9.0f, 4.0f, 12.0f, 2.0f);
        g.setColour (col::text.withAlpha (multi ? 1.0f : 0.45f));
        g.setFont (Fonts::get().title (12.0f).withExtraKerningFactor (0.04f));
        g.drawText (bandNames[b], juce::Rectangle<float> (s.getX() + 19.0f, s.getY() + 6.0f, 50.0f, 18.0f), juce::Justification::centredLeft, false);
        g.setColour (col::sub.withAlpha (multi ? 0.8f : 0.4f));
        g.setFont (Fonts::get().semi (8.5f));
        const float nameW = textWidth (Fonts::get().title (12.0f).withExtraKerningFactor (0.04f), bandNames[b]);
        g.drawText (juce::String::fromUTF8 (bandHints[b]), juce::Rectangle<float> (s.getX() + 25.0f + nameW, s.getY() + 6.0f, s.getWidth() - 64.0f - nameW, 18.0f),
                    juce::Justification::centredLeft, false);

        for (auto* k : { &bandAtk[b], &bandSus[b] })
            drawKnobFrame (*k);

        // gain bar track
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (s.getX() + 10.0f, s.getBottom() - 14.0f, s.getWidth() - 20.0f, 6.0f, 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.fillRect (s.getCentreX() - 0.5f, s.getBottom() - 16.0f, 1.0f, 10.0f);
    }
    if (! multi)
    {
        g.setColour (col::sub);
        g.setFont (Fonts::get().semi (9.5f));
        g.drawText ("Bands work in MULTIBAND mode", juce::Rectangle<float> (168.0f, 566.0f, 466.0f, 10.0f), juce::Justification::centred, false);
    }
    for (auto* k : { &xLow, &xHigh })
        drawKnobFrame (*k);
}

void Content::drawDisplay (juce::Graphics& g)
{
    const auto box = displayBox.toFloat();
    const auto area = box.reduced (12.0f, 10.0f).withTrimmedTop (12.0f);
    const float mid = area.getCentreY(), half = area.getHeight() * 0.5f;
    const int points = juce::jmin (historySize - 1, (int) area.getWidth());
    const int head = lastRead;

    // grid: 0 dB gain line + ±12 dB
    const float dash[] = { 3.0f, 4.0f };
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawDashedLine ({ area.getX(), mid, area.getRight(), mid }, dash, 2, 1.0f);
    for (float db : { 12.0f, -12.0f })
    {
        const float y = mid - db / 24.0f * half;
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawDashedLine ({ area.getX(), y, area.getRight(), y }, dash, 2, 1.0f);
    }

    auto levelToH = [half] (float lin)
    {
        const float db = juce::Decibels::gainToDecibels (lin, -60.0f);
        return half * juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 48.0f);
    };
    auto xAt = [&] (int i) { return area.getRight() - (float) (points - 1 - i) * area.getWidth() / (float) (points - 1); };
    auto idx = [&] (int i) { return (head - (points - 1 - i) + historySize) % historySize; };

    auto wave = [&] (const std::vector<float>& h)
    {
        juce::Path p;
        p.startNewSubPath (xAt (0), mid);
        for (int i = 0; i < points; ++i)
            p.lineTo (xAt (i), mid - levelToH (h[(size_t) idx (i)]));
        for (int i = points - 1; i >= 0; --i)
            p.lineTo (xAt (i), mid + levelToH (h[(size_t) idx (i)]));
        p.closeSubPath();
        return p;
    };

    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.fillPath (wave (hIn));
    const auto outPath = wave (hOut);
    g.setColour (col::accent.withAlpha (0.30f));
    g.fillPath (outPath);
    g.setColour (col::accent.withAlpha (0.75f));
    g.strokePath (outPath, juce::PathStrokeType (1.0f));

    // gain curve (what the shaper is doing right now)
    juce::Path gp;
    for (int i = 0; i < points; ++i)
    {
        const float y = mid - juce::jlimit (-1.0f, 1.0f, hGain[(size_t) idx (i)] / 24.0f) * half;
        if (i == 0) gp.startNewSubPath (xAt (i), y); else gp.lineTo (xAt (i), y);
    }
    g.setColour (col::gain);
    g.strokePath (gp, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // legend
    g.setFont (Fonts::get().title (9.0f).withExtraKerningFactor (0.05f));
    float lx = box.getX() + 14.0f;
    const float ly = box.getY() + 7.0f;
    for (auto [name, c] : { std::pair<const char*, juce::Colour> { "IN", juce::Colours::white.withAlpha (0.5f) },
                            { "OUT", col::accent }, { "GAIN", col::gain } })
    {
        g.setColour (c);
        g.fillRoundedRectangle (lx, ly + 3.0f, 10.0f, 4.0f, 2.0f);
        g.setColour (col::text.withAlpha (0.75f));
        g.drawText (name, juce::Rectangle<float> (lx + 14.0f, ly - 1.0f, 40.0f, 12.0f), juce::Justification::centredLeft, false);
        lx += 22.0f + textWidth (Fonts::get().title (9.0f), name) + 8.0f;
    }

    g.setColour (col::text.withAlpha (0.45f));
    g.setFont (Fonts::get().mono (8.5f));
    g.drawText ("+12 dB", juce::Rectangle<float> (area.getRight() - 50.0f, mid - half * 0.5f - 12.0f, 50.0f, 11.0f), juce::Justification::right, false);
    g.drawText ("-12 dB", juce::Rectangle<float> (area.getRight() - 50.0f, mid + half * 0.5f + 1.0f, 50.0f, 11.0f), juce::Justification::right, false);

    const float last = hGain[(size_t) head];
    const juce::String gtxt = (last > 0.05f ? "+" : "") + juce::String (last, 1) + " dB";
    g.setColour (col::gain);
    g.setFont (Fonts::get().mono (10.0f));
    g.drawText ("GAIN " + gtxt, juce::Rectangle<float> (box.getRight() - 140.0f, box.getY() + 5.0f, 126.0f, 13.0f), juce::Justification::right, false);

    if (proc.apvts.getRawParameterValue (param::delta)->load() > 0.5f)
    {
        g.setColour (col::gain);
        g.setFont (Fonts::get().title (10.0f));
        g.drawText ("DELTA LISTEN", juce::Rectangle<float> (box.getCentreX() - 60.0f, box.getY() + 5.0f, 120.0f, 13.0f), juce::Justification::centred, false);
    }
}

void Content::drawMeter (juce::Graphics& g)
{
    const auto m = meterBox.toFloat();
    for (int c = 0; c < 2; ++c)
    {
        const auto inner = juce::Rectangle<float> (m.getCentreX() - 10.0f + (float) c * 12.0f, m.getY() + 17.0f, 8.0f, 70.0f).reduced (2.0f);
        const float db = juce::Decibels::gainToDecibels (outDisp[c], -100.0f);
        const float h = inner.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 48.0f) / 54.0f);
        if (h <= 0.5f)
            continue;
        juce::ColourGradient grad (col::meterLo, 0.0f, inner.getBottom(), col::red, 0.0f, inner.getY(), false);
        grad.addColour (0.82, col::meterMid);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (inner.withTop (inner.getBottom() - h), 2.0f);
    }

    const juce::String minus = juce::String::fromUTF8 ("\xe2\x88\x92");
    juce::String txt = minus + juce::String::fromUTF8 ("\xe2\x88\x9e");
    if (outHold > 0.00001f)
    {
        const float db = juce::Decibels::gainToDecibels (outHold);
        txt = (db > 0.05f ? "+" : (db < -0.05f ? minus : juce::String())) + juce::String (std::abs (db), 1);
    }
    g.setColour (outHold > 1.0f ? col::red : col::accent2);
    g.setFont (Fonts::get().mono (9.0f));
    g.drawText (txt, juce::Rectangle<float> (m.getX(), m.getBottom() - 19.0f, m.getWidth(), 19.0f), juce::Justification::centred, false);
}

void Content::drawBandGains (juce::Graphics& g)
{
    if (! advanced || mode->getIndex() != 1)
        return;
    for (int b = 0; b < numBands; ++b)
    {
        const auto s = stripBox[b].toFloat();
        const float w = (s.getWidth() - 20.0f) * 0.5f;
        const float v = juce::jlimit (-1.0f, 1.0f, bandDisp[b] / 18.0f);
        const float cx = s.getCentreX(), y = s.getBottom() - 14.0f;
        const auto r = v >= 0.0f ? juce::Rectangle<float> (cx, y, w * v, 6.0f) : juce::Rectangle<float> (cx + w * v, y, -w * v, 6.0f);
        g.setColour (v >= 0.0f ? col::band[b] : col::cut);
        g.fillRoundedRectangle (r, 3.0f);
    }
}

void Content::paint (juce::Graphics& g)
{
    const float total = juce::jmax (1.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (bgCache.isNull() || std::abs (total - bgCacheScale) > 0.01f || bgCacheH != getHeight())
    {
        bgCacheScale = total;
        bgCacheH = getHeight();
        bgCache = juce::Image (juce::Image::ARGB, (int) std::ceil (designW * total), (int) std::ceil ((float) bgCacheH * total), true);
        juce::Graphics ig (bgCache);
        ig.addTransform (juce::AffineTransform::scale (total));
        drawBackground (ig);
    }
    g.drawImage (bgCache, juce::Rectangle<float> (0.0f, 0.0f, (float) designW, (float) bgCacheH));

    drawDisplay (g);
    drawMeter (g);
    drawBandGains (g);
}

void Content::tick()
{
    float blockMax = 0.0f;
    for (int c = 0; c < 2; ++c)
    {
        const float o = proc.outputPeak[c].exchange (0.0f);
        outDisp[c] = o > outDisp[c] ? o : outDisp[c] * 0.85f;
        blockMax = juce::jmax (blockMax, o);
    }
    if (blockMax >= outHold) { outHold = blockMax; holdCounter = 30; }
    else if (--holdCounter <= 0) outHold *= 0.8f;

    for (int b = 0; b < numBands; ++b)
    {
        const float v = proc.bandGainDb[b].load (std::memory_order_relaxed);
        bandDisp[b] = std::abs (v) > std::abs (bandDisp[b]) ? v : bandDisp[b] * 0.8f + v * 0.2f;
    }

    const int w = proc.histWrite.load (std::memory_order_acquire);
    while (lastRead != w)
    {
        lastRead = (lastRead + 1) % historySize;
        hIn[(size_t) lastRead] = proc.histIn[lastRead].load (std::memory_order_relaxed);
        hOut[(size_t) lastRead] = proc.histOut[lastRead].load (std::memory_order_relaxed);
        hGain[(size_t) lastRead] = proc.histGain[lastRead].load (std::memory_order_relaxed);
    }

    if (mode->getIndex() != shownMode)
        updateBandDim();

    // preset name follows host program changes and edits
    const int cur = proc.currentPreset.load();
    const bool dirty = presetDirty.load();
    const auto wanted = juce::String (factoryPresets()[(size_t) juce::jlimit (0, (int) factoryPresets().size() - 1, cur)].name) + (dirty ? " *" : "");
    if (presetBox.getText() != wanted)
        refreshPresetBox();

    repaint (displayBox.expanded (2));
    repaint (meterBox.expanded (2));
    if (advanced)
        for (auto& s : stripBox)
            repaint (s.withTrimmedTop (s.getHeight() - 20));
}
} // namespace uts::ui

//==============================================================================
TransientEditor::TransientEditor (TransientProcessor& p)
    : AudioProcessorEditor (&p), proc (p), content (p)
{
    addAndMakeVisible (content);
    tooltips.setLookAndFeel (nullptr);
    content.onAdvancedChanged = [this] (bool on) { applyAdvanced (on); };
    setResizable (true, true);
    setConstrainer (&constrainer);
    designHeight = proc.advancedOpen.load() ? uts::ui::advancedH : uts::ui::simpleH;
    constrainer.setFixedAspectRatio ((double) uts::ui::designW / (double) designHeight);
    constrainer.setSizeLimits (uts::ui::designW * 3 / 4, designHeight * 3 / 4, uts::ui::designW * 3, designHeight * 3);
    setSize ((int) (uts::ui::designW * 1.25), (int) std::round (designHeight * 1.25));
    startTimerHz (30);
}

TransientEditor::~TransientEditor() = default;

void TransientEditor::applyAdvanced (bool on)
{
    const float scale = (float) getWidth() / (float) uts::ui::designW;
    designHeight = on ? uts::ui::advancedH : uts::ui::simpleH;
    constrainer.setFixedAspectRatio ((double) uts::ui::designW / (double) designHeight);
    constrainer.setSizeLimits (uts::ui::designW * 3 / 4, designHeight * 3 / 4, uts::ui::designW * 3, designHeight * 3);
    setSize (getWidth(), (int) std::round ((float) designHeight * scale));
}

void TransientEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff0f0b17)); }

void TransientEditor::resized()
{
    const float s = (float) getWidth() / (float) uts::ui::designW;
    content.setBounds (0, 0, uts::ui::designW, designHeight);
    content.setTransform (juce::AffineTransform::scale (s));
}
