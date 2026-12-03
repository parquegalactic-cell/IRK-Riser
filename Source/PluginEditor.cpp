#include "PluginEditor.h"
#include "Presets.h"
#include <BinaryData.h>

using namespace irkui;

// ================================================================================================
// Look & feel
// ================================================================================================
IrkLookAndFeel::IrkLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff070b30));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, brand);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
}

void IrkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float rad = std::min (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c = r.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool hot_ = s.isMouseOverOrDragging();

    juce::Path track; track.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, a1, true);
    g.setColour (stroke.withAlpha (0.8f));
    g.strokePath (track, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val; val.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, std::max (a0 + 0.001f, ang), true);
    g.setColour (accent.withAlpha (hot_ ? 0.5f : 0.3f));
    g.strokePath (val, juce::PathStrokeType (8.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill (juce::ColourGradient (accent, c.x - rad, c.y + rad, cyan, c.x + rad, c.y - rad, false));
    g.strokePath (val, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float br = rad - 7.f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1f2a8a), c.x, c.y - br, juce::Colour (0xff070b30), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f);
    g.setColour (hot_ ? cyan.withAlpha (0.85f) : stroke.brighter (0.3f));
    g.drawEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f, 1.3f);

    const float px = c.x + std::sin (ang) * (br - 3.f), py = c.y - std::cos (ang) * (br - 3.f);
    const float qx = c.x + std::sin (ang) * (br * 0.35f), qy = c.y - std::cos (ang) * (br * 0.35f);
    g.setColour (juce::Colours::white);
    g.drawLine (qx, qy, px, py, 2.2f);
}

void IrkLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool hl, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const float ph = 16.f, pw = 30.f;
    auto pill = juce::Rectangle<float> (r.getX() + 1.f, r.getCentreY() - ph / 2.f, pw, ph);
    const bool on = b.getToggleState();
    if (on) { g.setColour (cyan.withAlpha (0.25f)); g.fillRoundedRectangle (pill.expanded (2.f), ph / 2.f + 2.f); }
    g.setColour (on ? brand.brighter (0.3f) : juce::Colour (0xff10174f));
    g.fillRoundedRectangle (pill, ph / 2.f);
    g.setColour (on ? cyan : stroke);
    g.drawRoundedRectangle (pill, ph / 2.f, 1.2f);
    const float kx = on ? pill.getRight() - ph / 2.f - 1.f : pill.getX() + ph / 2.f + 1.f;
    g.setColour (on ? juce::Colours::white : dim);
    g.fillEllipse (kx - 5.f, pill.getCentreY() - 5.f, 10.f, 10.f);
    g.setColour (hl ? juce::Colours::white : (on ? text : dim));
    g.setFont (font (11.f, true));
    g.drawText (b.getButtonText(), (int) (pill.getRight() + 7.f), 0, b.getWidth() - (int) pw - 8, b.getHeight(), juce::Justification::centredLeft);
}

void IrkLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& col, bool hl, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    auto c = col;
    if (! b.isEnabled()) c = c.withMultipliedSaturation (0.3f).withMultipliedBrightness (0.45f);
    else if (down) c = c.darker (0.25f); else if (hl) c = c.brighter (0.15f);
    g.setColour (c.withAlpha (0.4f));
    g.fillRoundedRectangle (r.expanded (1.5f), 10.f);
    g.setGradientFill (juce::ColourGradient (c.brighter (0.25f), 0.f, r.getY(), c.darker (0.25f), 0.f, r.getBottom(), false));
    g.fillRoundedRectangle (r, 9.f);
    g.setColour (c.brighter (0.5f).withAlpha (0.6f));
    g.drawRoundedRectangle (r, 9.f, 1.1f);
}

void IrkLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setColour (b.isEnabled() ? juce::Colours::white : juce::Colours::white.withAlpha (0.4f));
    g.setFont (font (12.5f, true));
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
}

void IrkLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h).reduced (0.5f);
    g.setColour (juce::Colour (0xff070b30));
    g.fillRoundedRectangle (r, 8.f);
    g.setColour (box.hasKeyboardFocus (true) ? cyan : stroke.brighter (0.2f));
    g.drawRoundedRectangle (r, 8.f, 1.2f);
    juce::Path p; const float cx = (float) w - 15.f, cy = (float) h * 0.5f;
    p.startNewSubPath (cx - 4.f, cy - 2.f); p.lineTo (cx, cy + 2.5f); p.lineTo (cx + 4.f, cy - 2.f);
    g.setColour (cyan);
    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void IrkLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    l.setBounds (10, 1, box.getWidth() - 30, box.getHeight() - 2);
    l.setFont (getComboBoxFont (box));
}

// ================================================================================================
// Knob / Segmented / ArrowSelector / PresetSelector / Dice / BpmBox
// ================================================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& title,
            std::function<juce::String (double)> fmt, const juce::String& help)
{
    setHelp (*this, help);
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true);
    slider.setMouseDragSensitivity (170);
    addAndMakeVisible (slider);
    att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, slider);
    if (auto* p = apvts.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));

    name.setText (title, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centred);
    name.setFont (font (10.f, true));
    name.setColour (juce::Label::textColourId, dim);
    name.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (name);

    value.setJustificationType (juce::Justification::centred);
    value.setFont (font (10.5f, true));
    value.setColour (juce::Label::textColourId, text);
    value.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (value);

    slider.onValueChange = [this, fmt] { value.setText (fmt (slider.getValue()), juce::dontSendNotification); };
    slider.onValueChange();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    name.setBounds (r.removeFromTop (14));
    value.setBounds (r.removeFromBottom (16));
    slider.setBounds (r);
}

Segmented::Segmented (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::StringArray l)
    : labels (std::move (l)), param (apvts.getParameter (id))
{
    att = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr);
    att->sendInitialUpdate();
}

void Segmented::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff070b30)); g.fillRoundedRectangle (r, 9.f);
    g.setColour (stroke); g.drawRoundedRectangle (r, 9.f, 1.2f);
    const float sw = r.getWidth() / (float) labels.size();
    for (int i = 0; i < labels.size(); ++i)
    {
        auto seg = juce::Rectangle<float> (r.getX() + sw * (float) i, r.getY(), sw, r.getHeight()).reduced (2.f);
        if (i == index)
        {
            g.setColour (cyan.withAlpha (0.25f)); g.fillRoundedRectangle (seg.expanded (1.5f), 8.f);
            g.setGradientFill (juce::ColourGradient (brand.brighter (0.35f), 0.f, seg.getY(), brand.darker (0.2f), 0.f, seg.getBottom(), false));
            g.fillRoundedRectangle (seg, 7.f);
        }
        g.setColour (i == index ? juce::Colours::white : dim);
        g.setFont (font (10.5f, true));
        g.drawText (labels[i], seg.toNearestInt(), juce::Justification::centred);
    }
}

void Segmented::mouseDown (const juce::MouseEvent& e)
{
    const int i = juce::jlimit (0, labels.size() - 1, (int) (e.position.x / ((float) getWidth() / (float) labels.size())));
    att->setValueAsCompleteGesture ((float) i);
}

ArrowSelector::ArrowSelector (juce::AudioProcessorValueTreeState& apvts, const juce::String& id)
    : param (apvts.getParameter (id))
{
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (param)) choices = c->choices;
    att = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr);
    att->sendInitialUpdate();
}

void ArrowSelector::setIndex (int i)
{
    const int n = choices.size();
    att->setValueAsCompleteGesture ((float) ((i % n + n) % n));
}

void ArrowSelector::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xd0070b30)); g.fillRoundedRectangle (r, 8.f);
    g.setColour (stroke.brighter (0.3f)); g.drawRoundedRectangle (r, 8.f, 1.1f);
    g.setColour (cyan); g.setFont (font (13.f, true));
    g.drawText ("<", 0, 0, 26, getHeight(), juce::Justification::centred);
    g.drawText (">", getWidth() - 26, 0, 26, getHeight(), juce::Justification::centred);
    g.setColour (text); g.setFont (font (11.5f, true));
    g.drawText (choices[index], 26, 0, getWidth() - 52, getHeight(), juce::Justification::centred);
}

void ArrowSelector::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 28) setIndex (index - 1);
    else if (e.x > getWidth() - 28) setIndex (index + 1);
    else
    {
        juce::PopupMenu m;
        for (int i = 0; i < choices.size(); ++i) m.addItem (i + 1, choices[i], true, i == index);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r > 0) setIndex (r - 1); });
    }
}

void ArrowSelector::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.001f) setIndex (index + (w.deltaY > 0 ? -1 : 1));
}

void PresetSelector::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xd0070b30)); g.fillRoundedRectangle (r, 11.f);
    g.setColour (cyan.withAlpha (0.55f)); g.drawRoundedRectangle (r, 11.f, 1.3f);
    const auto& l = irkPresets();
    const int cur = juce::jlimit (0, (int) l.size() - 1, proc.currentPreset);
    g.setColour (cyan); g.setFont (font (9.f, true));
    g.drawText (juce::String (l[(size_t) cur].category) + "   " + juce::String (cur + 1) + " / " + juce::String ((int) l.size()),
                30, 5, getWidth() - 60, 12, juce::Justification::centred);
    g.setColour (juce::Colours::white); g.setFont (font (15.f, true));
    g.drawText (l[(size_t) cur].name, 30, 17, getWidth() - 60, getHeight() - 20, juce::Justification::centred);
    g.setColour (cyan); g.setFont (font (18.f, true));
    g.drawText ("<", 0, 0, 30, getHeight(), juce::Justification::centred);
    g.drawText (">", getWidth() - 30, 0, 30, getHeight(), juce::Justification::centred);
}

void PresetSelector::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 32) proc.stepPreset (-1);
    else if (e.x > getWidth() - 32) proc.stepPreset (1);
    else
    {
        juce::PopupMenu m, sub;
        const auto& l = irkPresets();
        juce::String cat;
        bool tick = false;
        auto flush = [&]
        {
            if (cat.isNotEmpty()) m.addSubMenu (cat, sub, true, nullptr, tick);
            sub = juce::PopupMenu(); tick = false;
        };
        for (size_t i = 0; i < l.size(); ++i)
        {
            if (cat != l[i].category) { flush(); cat = l[i].category; }
            sub.addItem ((int) i + 1, l[i].name, true, (int) i == proc.currentPreset);
            if ((int) i == proc.currentPreset) tick = true;
        }
        flush();
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r > 0) proc.applyPreset (r - 1); });
    }
    repaint();
}

void PresetSelector::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.001f) { proc.stepPreset (w.deltaY > 0 ? -1 : 1); repaint(); }
}

void DiceButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    g.setColour (juce::Colour (0xd0070b30)); g.fillRoundedRectangle (r, 11.f);
    g.setColour (hover ? cyan : cyan.withAlpha (0.55f)); g.drawRoundedRectangle (r, 11.f, hover ? 1.8f : 1.3f);
    auto d = r.withSizeKeepingCentre (22.f, 22.f);
    g.setColour (hover ? juce::Colours::white : text);
    g.drawRoundedRectangle (d, 5.f, 1.8f);
    const float pr = 2.0f;
    for (auto pt : { juce::Point<float> (0.28f, 0.28f), juce::Point<float> (0.72f, 0.28f), juce::Point<float> (0.5f, 0.5f),
                     juce::Point<float> (0.28f, 0.72f), juce::Point<float> (0.72f, 0.72f) })
        g.fillEllipse (d.getX() + pt.x * d.getWidth() - pr, d.getY() + pt.y * d.getHeight() - pr, pr * 2.f, pr * 2.f);
}

void BpmBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xd0070b30)); g.fillRoundedRectangle (r, 10.f);
    g.setColour (stroke.brighter (0.4f)); g.drawRoundedRectangle (r, 10.f, 1.2f);
    g.setColour (dim); g.setFont (font (8.5f, true));
    g.drawText ("BPM", 0, 3, getWidth(), 10, juce::Justification::centred);
    g.setColour (juce::Colours::white); g.setFont (font (18.f, true));
    const double b = proc.effectiveBpm();
    g.drawText (juce::String (b, std::abs (b - std::round (b)) < 0.005 ? 0 : 1), 0, 10, getWidth(), getHeight() - 10, juce::Justification::centred);
}

void BpmBox::setBpm (double v)
{
    if (auto* hostP = proc.apvts.getParameter (ids::bpmAuto)) { hostP->beginChangeGesture(); hostP->setValueNotifyingHost (0.f); hostP->endChangeGesture(); }
    if (auto* p = proc.apvts.getParameter (ids::bpm))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) juce::jlimit (30.0, 300.0, v)));
        p->endChangeGesture();
    }
}

void BpmBox::mouseDrag (const juce::MouseEvent& e) { setBpm (std::round ((startBpm - e.getDistanceFromDragStartY() * 0.5) * 10.0) / 10.0); }
void BpmBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { setBpm (proc.effectiveBpm() + (w.deltaY > 0 ? 1.0 : -1.0)); }
void BpmBox::mouseDoubleClick (const juce::MouseEvent&)
{
    if (auto* p = proc.apvts.getParameter (ids::bpmAuto)) { p->beginChangeGesture(); p->setValueNotifyingHost (1.f); p->endChangeGesture(); }
}

// ================================================================================================
// Header with logo
// ================================================================================================
HeaderBar::HeaderBar()
{
    logo = juce::ImageCache::getFromMemory (BinaryData::irk_logo_png, BinaryData::irk_logo_pngSize);
    setInterceptsMouseClicks (false, false);
}

void HeaderBar::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float e = juce::jlimit (0.f, 1.f, energy);

    g.setGradientFill (juce::ColourGradient (brand.brighter (0.1f + 0.35f * e), 0.f, 0.f, juce::Colour (0xff070a45), b.getRight(), 0.f, false));
    g.fillRect (b);
    // animated diagonal stripes
    g.setColour (juce::Colours::white.withAlpha (0.035f + 0.04f * e));
    const float off = (float) std::fmod (t * 18.0, 28.0);
    for (float x = -60.f + off; x < b.getRight() + 60.f; x += 28.f) g.drawLine (x, b.getBottom(), x + 46.f, 0.f, 9.f);
    // neon bottom line
    g.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.35f + 0.5f * e), 0.f, 0.f, accent.withAlpha (0.2f), b.getRight(), 0.f, false));
    g.fillRect (0.f, b.getBottom() - 2.f, b.getWidth(), 2.f);

    if (logo.isValid())
    {
        const float lh = 54.f, lw = lh * (float) logo.getWidth() / (float) logo.getHeight();
        const auto r = juce::Rectangle<float> (22.f, 12.f, lw, lh);
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (cyan.withAlpha ((0.05f + 0.16f * e) / (float) i));
            g.drawImage (logo, r.expanded ((float) i * 2.2f), juce::RectanglePlacement::stretchToFit, true);
        }
        g.setColour (juce::Colours::white);
        g.drawImage (logo, r, juce::RectanglePlacement::stretchToFit, true);

        // "RISER" in neon next to the logo
        const juce::Font f (juce::FontOptions (31.f, juce::Font::bold | juce::Font::italic));
        g.setFont (f);
        const juce::Rectangle<int> tr ((int) (r.getRight() + 16.f), 14, 150, 40);
        for (int i = 3; i >= 1; --i) { g.setColour (cyan.withAlpha ((0.08f + 0.2f * e) / (float) i)); g.drawText ("RISER", tr.expanded (i), juce::Justification::centredLeft); }
        g.setColour (juce::Colours::white); g.drawText ("RISER", tr, juce::Justification::centredLeft);
        g.setColour (cyan.withAlpha (0.9f)); g.setFont (font (8.5f, true));
        g.drawText ("VOCAL RISERS  &  STUTTERS", tr.getX() + 2, 52, 190, 12, juce::Justification::centredLeft);
    }
}

// ================================================================================================
// Live spectrum
// ================================================================================================
LiveView::LiveView (IrkRiserAudioProcessor& p) : proc (p) { setInterceptsMouseClicks (false, false); }

void LiveView::tick()
{
    proc.readScope (timeData.data(), kFftSize);
    for (size_t i = 0; i < scope.size(); ++i) scope[i] = timeData[(size_t) kFftSize - scope.size() + i];
    std::copy (timeData.begin(), timeData.end(), fftData.begin());
    std::fill (fftData.begin() + kFftSize, fftData.end(), 0.f);
    window.multiplyWithWindowingTable (fftData.data(), (size_t) kFftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const double sr = std::max (8000.0, proc.sampleRate());
    for (int b = 0; b < kBands; ++b)
    {
        const double f0 = 40.0 * std::pow (16000.0 / 40.0, (double) b / kBands);
        const double f1 = 40.0 * std::pow (16000.0 / 40.0, (double) (b + 1) / kBands);
        int i0 = std::max (1, (int) (f0 * kFftSize / sr)), i1 = std::max (i0, (int) (f1 * kFftSize / sr));
        i1 = std::min (i1, kFftSize / 2 - 1);
        float m = 0.f;
        for (int i = i0; i <= i1; ++i) m = std::max (m, fftData[(size_t) i]);
        const float mag = m / ((float) kFftSize * 0.25f);
        const float db = 20.f * std::log10 (mag + 1e-7f) + 14.f * (float) b / (float) kBands;     // tilt: lift the highs
        const float v = juce::jmap (juce::jlimit (-80.f, -10.f, db), -80.f, -10.f, 0.f, 1.f);
        auto& L = level[(size_t) b];
        L += (v - L) * (v > L ? 0.65f : 0.14f);
        peak[(size_t) b] = std::max (L, peak[(size_t) b] - 0.012f);
    }
    const float e = std::max (proc.levelL(), proc.levelR());
    smoothEnergy += (e - smoothEnergy) * (e > smoothEnergy ? 0.5f : 0.1f);
}

void LiveView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a1050), 0.f, 0.f, juce::Colour (0xff04061f), 0.f, b.getBottom(), false));
    g.fillRoundedRectangle (b, 12.f);
    g.setColour (stroke); g.drawRoundedRectangle (b.reduced (0.5f), 12.f, 1.2f);

    const auto area = b.reduced (14.f, 8.f);
    const float base = area.getBottom() - area.getHeight() * 0.28f;      // bars grow up from here, faint reflection below
    const float maxH = base - area.getY();
    const float bw = area.getWidth() / (float) kBands;

    g.setColour (juce::Colours::white.withAlpha (0.05f));
    for (int i = 1; i < 4; ++i) g.drawHorizontalLine ((int) (base - maxH * (float) i / 4.f), area.getX(), area.getRight());

    for (int i = 0; i < kBands; ++i)
    {
        const float ripple = 0.035f + 0.03f * (float) std::sin (t * 2.2 + i * 0.35);
        const float v = std::max (level[(size_t) i], ripple);
        const float h = v * maxH;
        const float x = area.getX() + bw * (float) i;
        const auto bar = juce::Rectangle<float> (x + 1.f, base - h, std::max (1.5f, bw - 2.f), h);
        g.setColour (accent.withAlpha (0.18f)); g.fillRect (bar.expanded (1.5f, 0.f));
        g.setGradientFill (juce::ColourGradient (brand.brighter (0.2f), 0.f, base, cyan, 0.f, area.getY(), false));
        g.fillRect (bar);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.fillRect (x + 1.f, base - peak[(size_t) i] * maxH - 2.f, std::max (1.5f, bw - 2.f), 2.f);
        // reflection
        g.setColour (accent.withAlpha (0.16f));
        g.fillRect (bar.getX(), base + 2.f, bar.getWidth(), std::min (h * 0.35f, area.getBottom() - base - 2.f));
    }

    // oscilloscope line across the bars
    juce::Path p;
    float peakScope = 0.01f;
    for (auto v : scope) peakScope = std::max (peakScope, std::abs (v));
    const float gain = std::min (6.f, 0.9f / peakScope);
    for (size_t i = 0; i < scope.size(); ++i)
    {
        const float x = area.getX() + area.getWidth() * (float) i / (float) (scope.size() - 1);
        const float y = base - maxH * 0.5f - scope[i] * gain * maxH * 0.42f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.strokePath (p, juce::PathStrokeType (1.2f));

    // label
    const bool active = smoothEnergy > 0.002f;
    g.setColour (active ? cyan : dim);
    g.fillEllipse (b.getX() + 14.f, b.getY() + 10.f, 6.f, 6.f);
    g.setFont (font (9.f, true));
    g.drawText ("LIVE", (int) b.getX() + 24, (int) b.getY() + 6, 60, 14, juce::Justification::centredLeft);
}

// ================================================================================================
// WaveView
// ================================================================================================
void WaveView::refresh() { ui = proc.getUi(); repaint(); }

float WaveView::sampleToX (size_t s) const
{
    const auto l = takeLane();
    return l.getX() + (ui.takeLen ? (float) ((double) s / (double) ui.takeLen) * l.getWidth() : 0.f);
}

size_t WaveView::xToSample (float x) const
{
    const auto l = takeLane();
    const float f = juce::jlimit (0.f, 1.f, (x - l.getX()) / l.getWidth());
    return (size_t) ((double) f * (double) ui.takeLen);
}

void WaveView::seekTo (float x)
{
    const auto l = outLane();
    proc.seekPreview ((x - l.getX()) / l.getWidth());
}

void WaveView::mouseMove (const juce::MouseEvent& e)
{
    hoverX = (outLane().contains (e.position) && ui.outLen > 0) ? e.position.x : -1.f;
    setMouseCursor (hoverX >= 0.f ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::None; moved = false;
    if (ui.outLen > 0 && outLane().contains (e.position)) { drag = Drag::Seek; seekTo (e.position.x); return; }
    if (! ui.hasTake || ! takeLane().contains (e.position)) return;
    if (std::abs (e.position.x - sampleToX (ui.selA)) <= 9.f) drag = Drag::A;
    else if (std::abs (e.position.x - sampleToX (ui.selB)) <= 9.f) drag = Drag::B;
    else { drag = Drag::New; anchor = xToSample (e.position.x); }
}

void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::None) return;
    if (drag == Drag::Seek) { seekTo (e.position.x); hoverX = e.position.x; return; }
    const size_t s = xToSample (e.position.x);
    if (drag == Drag::A) { proc.setSelection (s, ui.selB); }
    else if (drag == Drag::B) { proc.setSelection (ui.selA, s); }
    else
    {
        if (e.getDistanceFromDragStart() < 4) return;
        moved = true;
        proc.setSelection (std::min (anchor, s), std::max (anchor, s));
    }
    ui = proc.getUi();
}

void WaveView::mouseUp (const juce::MouseEvent&)
{
    if (drag == Drag::New && ! moved)
    {
        for (auto& w : ui.words)
            if (anchor >= w.a && anchor <= w.b) { proc.setSelection (w.a, w.b); break; }
    }
    drag = Drag::None;
    ui = proc.getUi();
}

void WaveView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (panel2, 0.f, 0.f, juce::Colour (0xff050825), 0.f, b.getBottom(), false));
    g.fillRoundedRectangle (b, 14.f);
    g.setColour (stroke); g.drawRoundedRectangle (b.reduced (0.5f), 14.f, 1.3f);

    g.setFont (font (9.5f, true)); g.setColour (dim);
    g.drawText ("INPUT  -  CLICK A WORD OR DRAG A REGION", 18, 9, 320, 14, juce::Justification::centredLeft);
    g.drawText ("OUTPUT  -  CLICK OR DRAG TO LISTEN FROM ANY POINT", 18, 118, 380, 14, juce::Justification::centredLeft);

    const auto tl = takeLane(), ol = outLane();
    g.setColour (juce::Colour (0xff03051c)); g.fillRoundedRectangle (tl, 9.f); g.fillRoundedRectangle (ol, 9.f);
    g.setColour (stroke.withAlpha (0.8f)); g.drawRoundedRectangle (tl, 9.f, 1.f); g.drawRoundedRectangle (ol, 9.f, 1.f);

    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;

    // ---- take lane
    if (proc.isCapturing())
    {
        const float pulse = 0.5f + 0.5f * (float) std::sin (t * 6.0);
        const auto c = tl.getCentre();
        // live scope while recording
        float sc[512]; proc.readScope (sc, 512);
        juce::Path wp;
        for (int i = 0; i < 512; ++i)
        {
            const float x = tl.getX() + 8.f + (tl.getWidth() - 16.f) * (float) i / 511.f;
            const float y = c.y + juce::jlimit (-1.f, 1.f, sc[i] * 3.f) * (tl.getHeight() * 0.38f);
            if (i == 0) wp.startNewSubPath (x, y); else wp.lineTo (x, y);
        }
        g.setColour (hot.withAlpha (0.25f)); g.strokePath (wp, juce::PathStrokeType (5.f));
        g.setColour (hot); g.strokePath (wp, juce::PathStrokeType (1.6f));
        g.setColour (hot.withAlpha (0.3f + 0.4f * pulse)); g.fillEllipse (tl.getX() + 14.f, tl.getY() + 12.f, 10.f, 10.f);
        g.setFont (font (11.f, true)); g.setColour (hot);
        g.drawText ("REC  " + juce::String (proc.captureSeconds(), 1) + " s  -  press STOP when the take is done",
                    tl.toNearestInt().withTrimmedLeft (30).withTrimmedBottom (tl.getHeight() - 30), juce::Justification::centredLeft);
    }
    else if (! ui.hasTake)
    {
        const auto c = tl.getCentre();
        const float pulse = 0.5f + 0.5f * (float) std::sin (t * 2.0);
        g.setColour (cyan.withAlpha (0.18f + 0.2f * pulse)); g.drawEllipse (c.x - 24.f, c.y - 26.f, 48.f, 48.f, 6.f);
        g.setColour (cyan.withAlpha (0.8f)); g.drawEllipse (c.x - 24.f, c.y - 26.f, 48.f, 48.f, 2.f);
        g.setColour (dim); g.setFont (font (10.5f, true));
        g.drawText ("CAPTURE, PLAY YOUR VOCAL, STOP  -  OR DROP AN AUDIO FILE HERE", tl.toNearestInt().withTrimmedTop (66), juce::Justification::centred);
    }
    else
    {
        float mxAbs = 1e-4f;
        for (size_t i = 0; i < ui.takeMax.size(); ++i) mxAbs = std::max ({ mxAbs, ui.takeMax[i], -ui.takeMin[i] });
        const float half = tl.getHeight() * 0.5f - 6.f, cy = tl.getCentreY();
        const int cols = (int) ui.takeMax.size();
        const float colW = tl.getWidth() / (float) std::max (1, cols);
        for (int c = 0; c < cols; ++c)
        {
            const size_t smp = (size_t) ((double) c / cols * (double) ui.takeLen);
            bool inSel = smp >= ui.selA && smp <= ui.selB, inWord = false;
            for (auto& w : ui.words) if (smp >= w.a && smp <= w.b) { inWord = true; break; }
            g.setColour (inSel ? juce::Colour (0xffe6f0ff) : inWord ? juce::Colour (0xff6f8fe6) : juce::Colour (0xff2a3a82));
            const float x = tl.getX() + colW * (float) c;
            const float y0 = cy - ui.takeMax[(size_t) c] / mxAbs * half, y1 = cy - ui.takeMin[(size_t) c] / mxAbs * half;
            g.fillRect (x, y0, std::max (1.f, colW), std::max (1.f, y1 - y0));
        }
        for (auto& w : ui.words)
        {
            if (w.a >= ui.selA && w.b <= ui.selB) continue;
            g.setColour (accent.withAlpha (0.5f));
            g.drawRoundedRectangle (sampleToX (w.a), tl.getY() + 4.f, std::max (3.f, sampleToX (w.b) - sampleToX (w.a)), tl.getHeight() - 8.f, 5.f, 1.f);
        }
        const float x0 = sampleToX (ui.selA), x1 = sampleToX (ui.selB);
        const auto sel = juce::Rectangle<float> (x0, tl.getY() + 2.f, std::max (4.f, x1 - x0), tl.getHeight() - 4.f);
        g.setColour (accent.withAlpha (0.18f)); g.fillRoundedRectangle (sel, 6.f);
        g.setColour (cyan.withAlpha (0.35f)); g.drawRoundedRectangle (sel.expanded (1.5f), 7.f, 3.f);
        g.setColour (cyan); g.drawRoundedRectangle (sel, 6.f, 1.6f);
        g.fillRoundedRectangle (x0 - 2.f, tl.getCentreY() - 10.f, 4.f, 20.f, 2.f);
        g.fillRoundedRectangle (x1 - 2.f, tl.getCentreY() - 10.f, 4.f, 20.f, 2.f);
        g.setFont (font (9.f, true));
        g.drawText ("SELECTION  " + juce::String ((double) (ui.selB - ui.selA) / ui.sr, 2) + " s", (int) x0 + 6, (int) tl.getY() + 4, 140, 12, juce::Justification::topLeft);
    }

    // ---- output lane
    if (ui.outLen > 0 && ! ui.outMax.empty())
    {
        float mxAbs = 1e-4f;
        for (size_t i = 0; i < ui.outMax.size(); ++i) mxAbs = std::max ({ mxAbs, ui.outMax[i], -ui.outMin[i] });
        const float half = ol.getHeight() * 0.5f - 6.f, cy = ol.getCentreY();
        const int cols = (int) ui.outMax.size();
        juce::Path p;
        for (int c = 0; c < cols; ++c)
        {
            const float x = ol.getX() + ol.getWidth() * (float) c / (float) (cols - 1);
            const float y = cy - std::max (0.02f, ui.outMax[(size_t) c] / mxAbs) * half;
            if (c == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        for (int c = cols - 1; c >= 0; --c)
        {
            const float x = ol.getX() + ol.getWidth() * (float) c / (float) (cols - 1);
            p.lineTo (x, cy - std::min (-0.02f, ui.outMin[(size_t) c] / mxAbs) * half);
        }
        p.closeSubPath();

        const float f = proc.previewFraction();
        const bool playing = f >= 0.f;
        const float tfx = ui.takeFrac >= 0.f ? ol.getX() + ui.takeFrac * ol.getWidth() : -1.f;
        const float px = ol.getX() + f * ol.getWidth();
        auto fillWith = [&] (float a)
        {
            g.setColour (accent.withAlpha (0.2f * a)); g.strokePath (p, juce::PathStrokeType (5.f));
            g.setGradientFill (juce::ColourGradient (brand.withAlpha (0.65f * a), ol.getX(), 0.f, cyan.withAlpha (a), ol.getRight(), 0.f, false));
            g.fillPath (p);
            g.setColour (juce::Colours::white.withAlpha (0.55f * a)); g.strokePath (p, juce::PathStrokeType (1.f));
        };
        if (playing)
        {
            g.saveState();
            g.reduceClipRegion (juce::Rectangle<int> ((int) ol.getX(), (int) ol.getY(), (int) (px - ol.getX()) + 1, (int) ol.getHeight()));
            fillWith (1.f);
            g.restoreState();
            g.saveState();
            g.reduceClipRegion (juce::Rectangle<int> ((int) px, (int) ol.getY(), (int) (ol.getRight() - px) + 1, (int) ol.getHeight()));
            fillWith (0.38f);
            g.restoreState();
        }
        else
        {
            fillWith (1.f);
            // idle shimmer sweeping across the riser
            g.saveState();
            g.reduceClipRegion (p);
            const float sx = ol.getX() - 80.f + (float) std::fmod (t * 0.3, 1.0) * (ol.getWidth() + 160.f);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.f), sx - 70.f, 0.f, juce::Colours::white.withAlpha (0.f), sx + 70.f, 0.f, false));
            juce::ColourGradient sh (juce::Colours::white.withAlpha (0.f), sx - 70.f, 0.f, juce::Colours::white.withAlpha (0.f), sx + 70.f, 0.f, false);
            sh.addColour (0.5, juce::Colours::white.withAlpha (0.22f));
            g.setGradientFill (sh);
            g.fillRect (ol);
            g.restoreState();
        }

        if (playing)
        {
            juce::ColourGradient gl (cyan.withAlpha (0.f), px - 18.f, 0.f, cyan.withAlpha (0.f), px + 18.f, 0.f, false);
            gl.addColour (0.5, cyan.withAlpha (0.45f));
            g.setGradientFill (gl); g.fillRect (px - 18.f, ol.getY() + 2.f, 36.f, ol.getHeight() - 4.f);
            g.setColour (juce::Colours::white); g.fillRect (px - 0.75f, ol.getY() + 2.f, 1.5f, ol.getHeight() - 4.f);
            juce::Random rng ((int) (t * 14.0));
            for (int k = 0; k < 9; ++k)
            {
                const float sx2 = px + (rng.nextFloat() - 0.5f) * 26.f, sy = cy + (rng.nextFloat() - 0.5f) * half * 1.7f;
                const float sr2 = 0.8f + rng.nextFloat() * 1.8f;
                g.setColour (juce::Colours::white.withAlpha (0.35f + 0.5f * rng.nextFloat()));
                g.fillEllipse (sx2 - sr2, sy - sr2, sr2 * 2.f, sr2 * 2.f);
            }
        }
        if (tfx >= 0.f)
        {   // where the riser ends and the take begins
            g.setColour (cyan.withAlpha (0.14f)); g.fillRect (tfx, ol.getY() + 2.f, ol.getRight() - tfx, ol.getHeight() - 4.f);
            g.setColour (cyan.withAlpha (0.9f)); g.fillRect (tfx - 0.5f, ol.getY() + 2.f, 1.f, ol.getHeight() - 4.f);
            g.setFont (font (9.f, true));
            g.drawText ("RISER", (int) ol.getX() + 8, (int) ol.getY() + 4, 60, 12, juce::Justification::topLeft);
            g.drawText ("TAKE", (int) tfx + 6, (int) ol.getY() + 4, 50, 12, juce::Justification::topLeft);
        }
        if (hoverX >= 0.f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (hoverX - 0.5f, ol.getY() + 2.f, 1.f, ol.getHeight() - 4.f);
            const double secs = (double) ui.outLen / ui.sr * juce::jlimit (0.0, 1.0, (double) ((hoverX - ol.getX()) / ol.getWidth()));
            g.setColour (juce::Colours::white); g.setFont (font (9.5f, true));
            g.drawText (juce::String (secs, 2) + " s", (int) hoverX + 5, (int) ol.getBottom() - 16, 60, 12, juce::Justification::centredLeft);
        }
        g.setColour (dim); g.setFont (font (9.5f, true));
        g.drawText (juce::String ((double) ui.outLen / ui.sr, 2) + " s", ol.toNearestInt().reduced (8, 4), juce::Justification::topRight);
    }
    else
    {
        g.setColour (stroke); g.drawLine (ol.getX() + 10.f, ol.getCentreY(), ol.getRight() - 10.f, ol.getCentreY(), 1.2f);
        g.setColour (dim); g.setFont (font (10.5f, true));
        g.drawText (ui.hasTake ? "RENDERING..." : "THE RISER WILL APPEAR HERE", ol.toNearestInt(), juce::Justification::centred);
    }
    if (proc.isRendering() && ui.hasTake)
    {
        g.setColour (cyan); g.setFont (font (9.5f, true));
        g.drawText ("RENDERING...", ol.toNearestInt().reduced (8, 4), juce::Justification::topLeft);
    }
}

// ================================================================================================
// DragButton
// ================================================================================================
void DragButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool ok = proc.hasOutput();
    const auto c = ok ? (hover ? cyan : accent) : stroke;
    if (ok) { g.setColour (c.withAlpha (hover ? 0.35f : 0.2f)); g.fillRoundedRectangle (r.expanded (2.f), 12.f); }
    g.setColour (juce::Colour (0xff070b30)); g.fillRoundedRectangle (r, 10.f);
    g.setColour (c.withAlpha (ok ? 0.95f : 0.5f)); g.drawRoundedRectangle (r, 10.f, 1.6f);
    g.setColour (ok ? juce::Colours::white : dim); g.setFont (font (12.5f, true));
    g.drawText ("DRAG TO DAW", getLocalBounds(), juce::Justification::centred);
}

void DragButton::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 8 || ! proc.hasOutput()) return;
    const auto f = proc.makeExportFile();
    if (! proc.exportWav (f)) return;
    dragging = true;
    juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; });
}

void DragButton::mouseDoubleClick (const juce::MouseEvent&)
{
    if (! proc.hasOutput()) return;
    chooser = std::make_unique<juce::FileChooser> ("Save riser as WAV",
        juce::File::getSpecialLocation (juce::File::userDesktopDirectory).getChildFile ("IRK_riser.wav"), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f != juce::File()) proc.exportWav (f.withFileExtension ("wav"));
                          });
}

// ================================================================================================
// Help overlay
// ================================================================================================
void HelpOverlay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xf2040623)); g.fillRoundedRectangle (b, 14.f);
    g.setColour (cyan.withAlpha (0.6f)); g.drawRoundedRectangle (b.reduced (0.5f), 14.f, 1.5f);

    g.setColour (juce::Colours::white); g.setFont (font (17.f, true));
    g.drawText ("HOW IT WORKS", 24, 14, 300, 24, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (font (10.f, true));
    g.drawText ("click anywhere to close", getWidth() - 224, 16, 200, 16, juce::Justification::centredRight);

    const char* steps[] = {
        "1   CAPTURE  ->  press play on your vocal in the DAW  ->  STOP.  (or drop an audio file on the plugin)",
        "2   Click one of the blue word boxes, or drag over the waveform to pick your own piece. Drag the edges to trim it.",
        "3   The riser builds itself. Click or drag on the OUTPUT bar to listen from any point.",
        "4   Flip through presets with < > or the mouse wheel. The dice makes a random one.",
        "5   DRAG TO DAW  ->  drop it in the playlist. Its length matches your tempo (double-click = save WAV)." };
    g.setFont (font (11.5f, true));
    int y = 48;
    for (auto* s : steps) { g.setColour (text); g.drawText (s, 24, y, getWidth() - 48, 18, juce::Justification::centredLeft); y += 22; }

    struct Item { const char* k; const char* v; };
    const Item left[] = {
        { "LENGTH", "How long the riser is, in beats/bars of your project tempo." },
        { "PITCH", "How many semitones the riser climbs by the end. +12 = one octave." },
        { "CURVE", "When the pitch climbs: left = from the start, right = at the very end." },
        { "SWEEP", "A filter that opens: starts dark and ends bright." },
        { "HP RISE", "Slowly removes bass: the riser gets thin and tense before the drop." },
        { "NOISE", "Adds a rising noise layer (the classic 'shhhh')." },
        { "BUILD", "Shape of the swell: low = even, high = quiet at first and explodes at the end." },
        { "DRIVE", "Saturation: more aggressive, thicker, more present." },
        { "SIZE / TONE", "Reverb size (tail length) and colour (dark <-> bright). The engine of the riser." },
        { "WIDTH", "Stereo width. 200% = very wide." },
        { "DRY WORD", "Keeps the original word at the very end of the riser." } };
    const Item right[] = {
        { "TREMOLO", "Chops the riser into pulses. RATE = speed, DEPTH = how deep, ACCEL = speeds up." },
        { "PHASER", "Moving, swirly colour. MIX sets the amount." },
        { "CHORUS", "Thickens and widens the sound." },
        { "ECHO", "Ping-pong echo in dotted 1/8 notes, synced to the tempo." },
        { "LOW CUT", "Cuts bass of the final result so it never muddies your mix." },
        { "LEVEL", "Output volume. The riser is always normalised first." },
        { "END FADE", "0 = hard cut at the loudest point (best before a drop). Up = fades out at the end." },
        { "STUTTERS", "REPEATS = how many hits, RATE = speed, FADE IN = volume ramp, PAN = ping-pong L/R." },
        { "REVERSE / x2", "Plays each hit backwards / makes the repeats get faster." },
        { "MONITOR", "VOX ONLY = just the riser, WITH BEAT = riser + your mix, BEFORE/AFTER = dry word, then riser." },
        { "HOST", "Takes the BPM from your DAW. Drag the BPM box to set it by hand." } };
    const int colW = (getWidth() - 72) / 2;
    int yL = 176, yR = 176;
    for (auto& it : left)
    {
        g.setColour (cyan); g.setFont (font (10.5f, true)); g.drawText (it.k, 24, yL, 92, 34, juce::Justification::topLeft);
        g.setColour (text); g.setFont (font (10.5f)); g.drawFittedText (it.v, 118, yL, colW - 96, 34, juce::Justification::topLeft, 2);
        yL += 44;
    }
    for (auto& it : right)
    {
        const int x = 24 + colW + 24;
        g.setColour (cyan); g.setFont (font (10.5f, true)); g.drawText (it.k, x, yR, 92, 34, juce::Justification::topLeft);
        g.setColour (text); g.setFont (font (10.5f)); g.drawFittedText (it.v, x + 94, yR, colW - 96, 34, juce::Justification::topLeft, 2);
        yR += 44;
    }
}

// ================================================================================================
// Editor
// ================================================================================================
static juce::String pctText (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }
static const char* kDefaultHelp = "Hover any knob or button to see what it does.  Click ? for the full guide.";

IrkRiserAudioProcessorEditor::IrkRiserAudioProcessorEditor (IrkRiserAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), wave (p), live (p), bpmBox (p), presetSel (p),
      modeSel (p.apvts, ids::mode, { "RISER", "STUTTERS" }),
      monitorSel (p.apvts, ids::monitor, { "VOX ONLY", "WITH BEAT", "BEFORE / AFTER" }),
      typeSel (p.apvts, ids::type), dragBtn (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);
    helpText = kDefaultHelp;

    auto& A = proc.apvts;
    auto fmtPct = [] (double v) { return pctText (v); };
    kPitch = std::make_unique<Knob> (A, ids::pitch, "PITCH", [] (double v) { return "+" + juce::String (v, 1) + " st"; },
        "PITCH: how many semitones the riser climbs by the end (0 = stays in tune, +12 = one octave up).");
    kCurve = std::make_unique<Knob> (A, ids::curve, "CURVE", fmtPct,
        "CURVE: when the pitch climbs. Left = it rises from the start, right = it stays low and shoots up at the very end.");
    kSweep = std::make_unique<Knob> (A, ids::sweep, "SWEEP", fmtPct,
        "SWEEP: a filter that opens during the riser: it starts dark/muffled and ends bright.");
    kHp = std::make_unique<Knob> (A, ids::hpRise, "HP RISE", fmtPct,
        "HP RISE: gradually removes the low end while it builds, so the riser gets thin and tense right before the drop.");
    kNoise = std::make_unique<Knob> (A, ids::noise, "NOISE", fmtPct,
        "NOISE: adds a rising noise layer under the voice (the classic riser 'shhhh').");
    kBuild = std::make_unique<Knob> (A, ids::build, "BUILD", fmtPct,
        "BUILD: shape of the swell. Low = grows evenly, high = almost silent at first and explodes at the end.");
    kDrive = std::make_unique<Knob> (A, ids::drive, "DRIVE", fmtPct,
        "DRIVE: saturation. Makes the riser thicker, more aggressive and more present in the mix.");
    kDriveS = std::make_unique<Knob> (A, ids::drive, "DRIVE", fmtPct,
        "DRIVE: saturation. Makes the stutters thicker, more aggressive and more present in the mix.");
    kSize = std::make_unique<Knob> (A, ids::size, "SIZE", fmtPct,
        "SIZE: reverb size. Bigger = longer, wider tail. This is the engine of the riser.");
    kTone = std::make_unique<Knob> (A, ids::tone, "TONE", [] (double v) { return v < 0.34 ? juce::String ("Dark ") + juce::String (juce::roundToInt (v * 100)) : v > 0.66 ? juce::String ("Bright ") + juce::String (juce::roundToInt (v * 100)) : juce::String ("Warm ") + juce::String (juce::roundToInt (v * 100)); },
        "TONE: colour of the reverb. Left = dark and soft, right = bright and airy.");
    kWidth = std::make_unique<Knob> (A, ids::width, "WIDTH", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; },
        "WIDTH: stereo width of the reverb. 100% = normal, 200% = very wide.");
    kTremDepth = std::make_unique<Knob> (A, ids::tremDepth, "DEPTH", fmtPct,
        "TREMOLO DEPTH: how deeply the volume is chopped. 100% = full on/off gate.");
    kTremAccel = std::make_unique<Knob> (A, ids::tremAccel, "ACCEL", fmtPct,
        "TREMOLO ACCEL: makes the pulses get faster and faster until the end of the riser.");
    kPhaserMix = std::make_unique<Knob> (A, ids::phaserMix, "MIX", fmtPct, "PHASER MIX: amount of phaser swirl.");
    kChorusMix = std::make_unique<Knob> (A, ids::chorusMix, "MIX", fmtPct, "CHORUS MIX: amount of chorus thickening.");
    kEchoMix = std::make_unique<Knob> (A, ids::echoMix, "MIX", fmtPct, "ECHO MIX: amount of ping-pong echo (dotted 1/8, synced to your BPM).");
    kLowCut = std::make_unique<Knob> (A, ids::lowCut, "LOW CUT", [] (double v) { return juce::String (juce::roundToInt (v)) + " Hz"; },
        "LOW CUT: removes bass from the final result so the riser never muddies your mix.");
    kLevel = std::make_unique<Knob> (A, ids::level, "LEVEL", [] (double v) { return juce::String (v, 1) + " dB"; },
        "LEVEL: output volume. The riser is always normalised first, so this is easy to set.");
    kEndFade = std::make_unique<Knob> (A, ids::endFade, "END FADE", fmtPct,
        "END FADE: 0% = hard cut at the loudest point (best right before a drop). Turn up to fade out smoothly at the end.");
    kRepeats = std::make_unique<Knob> (A, ids::repeats, "REPEATS", [] (double v) { return juce::String (juce::roundToInt (v)); },
        "REPEATS: how many times the piece of voice is repeated.");
    kFade = std::make_unique<Knob> (A, ids::fadeIn, "FADE IN", fmtPct,
        "FADE IN: the repeats get louder one after another. 0% = all the same volume.");
    kPan = std::make_unique<Knob> (A, ids::pan, "PAN", fmtPct,
        "PAN: how far the repeats bounce between left and right.");
    kRevLevel = std::make_unique<Knob> (A, ids::revLevel, "LEVEL", fmtPct,
        "REVERB LEVEL: amount of reverb tail after the stutters.");

    for (auto* k : { kPitch.get(), kCurve.get(), kSweep.get(), kHp.get(), kNoise.get(), kBuild.get(), kDrive.get(), kDriveS.get(), kSize.get(),
                     kTone.get(), kWidth.get(), kTremDepth.get(), kTremAccel.get(), kPhaserMix.get(), kChorusMix.get(), kEchoMix.get(),
                     kLowCut.get(), kLevel.get(), kEndFade.get(), kRepeats.get(), kFade.get(), kPan.get(), kRevLevel.get() })
        content.addAndMakeVisible (*k);

    auto setupCombo = [&] (juce::ComboBox& cb, const juce::String& id, std::unique_ptr<CA>& att, const juce::String& help)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (A.getParameter (id))) cb.addItemList (c->choices, 1);
        content.addAndMakeVisible (cb);
        att = std::make_unique<CA> (A, id, cb);
        setHelp (cb, help);
    };
    setupCombo (lengthBox, ids::length, aLength, "LENGTH: how long the riser is, in beats / bars of your project tempo. Longer = more tension.");
    setupCombo (tremRateBox, ids::tremRate, aTremRate, "TREMOLO RATE: speed of the pulses as a note value (1/16 = four per beat).");
    setupCombo (rateBox, ids::rate, aRate, "STUTTER RATE: speed of the repeats as a note value (1/16 = four per beat, 1/32 = eight per beat).");

    auto setupToggle = [&] (juce::ToggleButton& b, const juce::String& id, std::unique_ptr<BA>& att, const juce::String& help)
    {
        content.addAndMakeVisible (b);
        att = std::make_unique<BA> (A, id, b);
        setHelp (b, help);
    };
    setupToggle (loopBtn, ids::loop, aLoop, "LOOP: the preview repeats until you stop it.");
    setupToggle (hostBtn, ids::bpmAuto, aHost, "HOST: takes the BPM from your DAW. Turn off (or drag the BPM box) to set it by hand.");
    setupToggle (dryBtn, ids::dryEnd, aDry, "TAKE AFTER RISER: the preview plays the riser and then your word, like in the DAW. Dragging exports only the riser (your vocal is already on the track).");
    setupToggle (tremBtn, ids::tremOn, aTrem, "TREMOLO ON/OFF: chops the riser into rhythmic pulses.");
    setupToggle (phaserBtn, ids::phaserOn, aPhaser, "PHASER: moving, swirly colour on the riser.");
    setupToggle (chorusBtn, ids::chorusOn, aChorus, "CHORUS: thickens and widens the riser.");
    setupToggle (echoBtn, ids::echoOn, aEcho, "ECHO: ping-pong echo in dotted 1/8 notes, synced to the tempo.");
    setupToggle (reverseBtn, ids::reverse, aReverse, "REVERSE: plays each repeat backwards.");
    setupToggle (accelBtn, ids::accel, aAccel, "ACCEL x2: every repeat comes faster than the last one.");

    for (auto* c : std::initializer_list<juce::Component*> { &header, &wave, &live, &bpmBox, &presetSel, &dice, &modeSel, &monitorSel, &typeSel, &dragBtn,
                                                              &captureBtn, &previewBtn, &clearBtn, &helpBtn })
        content.addAndMakeVisible (*c);
    content.addChildComponent (helpOverlay);

    setHelp (captureBtn, "CAPTURE: press it, play your vocal in the DAW, press STOP. The plugin finds the words by itself.");
    setHelp (previewBtn, "PREVIEW: plays the riser from the start (the DAW must be playing). You can also click the OUTPUT bar.");
    setHelp (clearBtn, "CLEAR: throws away the current take so you can capture a new one.");
    setHelp (helpBtn, "HELP: full guide to every control.");
    setHelp (dragBtn, "DRAG TO DAW: drag this into your playlist to drop the riser as audio. Double-click = save as WAV.");
    setHelp (monitorSel, "MONITOR: VOX ONLY = only the riser, WITH BEAT = riser + your mix, BEFORE / AFTER = the dry word, then the riser.");
    setHelp (modeSel, "MODE: RISER builds a long swell from your word. STUTTERS repeats a small piece of it.");
    setHelp (typeSel, "RISER TYPE: the sound engine. Reverse Verb, Shimmer, Stutter Build, Granular, Gated Pulse or Tape Rise.");
    setHelp (presetSel, "PRESET: click < > or use the mouse wheel to flip through presets. Click the name for the full list.");
    setHelp (dice, "RANDOM: builds a new random sound. Press until you like it!");
    setHelp (bpmBox, "BPM: tempo used to size the riser. Drag up/down to change, double-click to follow the DAW again.");
    setHelp (wave, "Pick the word you want in the INPUT bar. Click or drag in the OUTPUT bar to listen from any point.");
    setHelp (live, "LIVE: real-time spectrum of what the plugin is playing.");

    captureBtn.onClick = [this] { if (proc.isCapturing()) proc.stopCapture(); else proc.startCapture(); };
    previewBtn.onClick = [this] { if (proc.isPreviewing()) proc.stopPreview(); else proc.startPreview(); };
    clearBtn.onClick = [this] { proc.clearTake(); };
    helpBtn.onClick = [this] { helpOverlay.setVisible (! helpOverlay.isVisible()); };
    dice.onClick = [this] { proc.randomize(); };
    captureBtn.setColour (juce::TextButton::buttonColourId, accent);
    previewBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c8f6a));
    clearBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a2570));
    helpBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a2570));

    content.addMouseListener (this, true);

    setResizable (true, true);
    setResizeLimits (600, 556, 1500, 1390);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setSize (W, H);

    lastStutter = ! stutterMode();   // force first layout
    applyMode();
    startTimerHz (30);
}

IrkRiserAudioProcessorEditor::~IrkRiserAudioProcessorEditor()
{
    stopTimer();
    content.removeMouseListener (this);
    setLookAndFeel (nullptr);
}

bool IrkRiserAudioProcessorEditor::isInterestedInFileDrag (const juce::StringArray& f)
{
    for (auto& s : f)
    {
        const auto ext = juce::File (s).getFileExtension().toLowerCase();
        if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".mp3" || ext == ".flac" || ext == ".ogg") return true;
    }
    return false;
}

void IrkRiserAudioProcessorEditor::filesDropped (const juce::StringArray& f, int, int)
{
    if (f.size() > 0) proc.loadAudioFile (juce::File (f[0]));
}

void IrkRiserAudioProcessorEditor::showHelpFor (juce::Component* c)
{
    juce::String t = kDefaultHelp;
    for (auto* x = c; x != nullptr && x != &content; x = x->getParentComponent())
        if (x->getProperties().contains ("help")) { t = x->getProperties()["help"].toString(); break; }
    if (t != helpText) { helpText = t; repaint (0, (int) (788 * scale), getWidth(), getHeight()); }
}

void IrkRiserAudioProcessorEditor::mouseEnter (const juce::MouseEvent& e) { showHelpFor (e.eventComponent); }
void IrkRiserAudioProcessorEditor::mouseExit (const juce::MouseEvent&) { showHelpFor (nullptr); }

void IrkRiserAudioProcessorEditor::applyMode()
{
    const bool st = stutterMode();
    if (st == lastStutter) return;
    lastStutter = st;
    for (auto* c : std::initializer_list<juce::Component*> { kPitch.get(), kCurve.get(), kSweep.get(), kHp.get(), kNoise.get(), kBuild.get(), kDrive.get(),
                                                              kWidth.get(), &lengthBox, &dryBtn, &typeSel })
        c->setVisible (! st);
    for (auto* c : std::initializer_list<juce::Component*> { kRepeats.get(), kFade.get(), kPan.get(), kDriveS.get(), kRevLevel.get(), &rateBox, &reverseBtn, &accelBtn })
        c->setVisible (st);
    layoutControls();
    repaint();
}

void IrkRiserAudioProcessorEditor::layoutControls()
{
    const bool st = lastStutter;
    cards.clear(); captions.clear();

    content.setBounds (0, 0, W, H);
    header.setBounds (0, 0, W, 78);
    modeSel.setBounds (300, 25, 150, 28);
    bpmBox.setBounds (462, 17, 62, 44);
    hostBtn.setBounds (530, 28, 60, 22);
    presetSel.setBounds (596, 14, 226, 50);
    dice.setBounds (830, 17, 46, 44);

    wave.setBounds (24, 88, 852, 244);
    typeSel.setBounds (24 + 852 / 2 - 120, 92, 240, 24);
    live.setBounds (24, 340, 852, 62);

    captureBtn.setBounds (24, 410, 140, 38);
    previewBtn.setBounds (172, 410, 120, 38);
    loopBtn.setBounds (302, 419, 62, 22);
    clearBtn.setBounds (366, 410, 58, 38);
    monitorSel.setBounds (434, 414, 210, 30);
    helpBtn.setBounds (654, 410, 40, 38);
    dragBtn.setBounds (704, 410, 172, 38);
    helpOverlay.setBounds (24, 88, 852, 696);

    const int y1 = 458, h1 = 164, y2 = 632, h2 = 152;
    cards.push_back ({ st ? "STUTTER" : "RISER", { 24, y1, 600, h1 } });
    cards.push_back ({ "REVERB", { 636, y1, 240, h1 } });
    cards.push_back ({ "TREMOLO", { 24, y2, 300, h2 } });
    cards.push_back ({ "PHASER  /  CHORUS  /  ECHO", { 336, y2, 300, h2 } });
    cards.push_back ({ "OUTPUT", { 648, y2, 228, h2 } });

    const int ky = y1 + 34, kw = 62, kh = 94, kx = 168;
    lengthBox.setBounds (36, y1 + 52, 124, 26);
    rateBox.setBounds (36, y1 + 52, 124, 26);
    captions.push_back ({ st ? "STUTTER RATE" : "LENGTH", 38, y1 + 36, 110 });
    kPitch->setBounds (kx, ky, kw, kh); kCurve->setBounds (kx + kw, ky, kw, kh); kSweep->setBounds (kx + kw * 2, ky, kw, kh);
    kHp->setBounds (kx + kw * 3, ky, kw, kh); kNoise->setBounds (kx + kw * 4, ky, kw, kh); kBuild->setBounds (kx + kw * 5, ky, kw, kh);
    kDrive->setBounds (kx + kw * 6, ky, kw, kh);
    kRepeats->setBounds (kx, ky, kw, kh); kFade->setBounds (kx + kw, ky, kw, kh); kPan->setBounds (kx + kw * 2, ky, kw, kh);
    kDriveS->setBounds (kx + kw * 3, ky, kw, kh);
    dryBtn.setBounds (36, y1 + 100, 150, 22);
    reverseBtn.setBounds (36, y1 + 92, 110, 22);
    accelBtn.setBounds (36, y1 + 118, 110, 22);

    kSize->setBounds (648, ky, 70, kh); kTone->setBounds (720, ky, 70, kh);
    kWidth->setBounds (792, ky, 70, kh); kRevLevel->setBounds (792, ky, 70, kh);

    tremBtn.setBounds (36, y2 + 34, 80, 22);
    captions.push_back ({ "RATE", 38, y2 + 66, 110 });
    tremRateBox.setBounds (36, y2 + 82, 110, 26);
    kTremDepth->setBounds (170, y2 + 40, 68, 94); kTremAccel->setBounds (244, y2 + 40, 68, 94);

    phaserBtn.setBounds (346, y2 + 34, 90, 22); kPhaserMix->setBounds (352, y2 + 54, 66, 92);
    chorusBtn.setBounds (442, y2 + 34, 90, 22); kChorusMix->setBounds (448, y2 + 54, 66, 92);
    echoBtn.setBounds (538, y2 + 34, 90, 22);   kEchoMix->setBounds (544, y2 + 54, 66, 92);

    kLowCut->setBounds (656, y2 + 40, 66, 94); kLevel->setBounds (722, y2 + 40, 66, 94); kEndFade->setBounds (788, y2 + 40, 66, 94);
}

void IrkRiserAudioProcessorEditor::resized()
{
    scale = (float) getWidth() / (float) W;
    content.setTransform (juce::AffineTransform::scale (scale));
    content.setBounds (0, 0, W, H);
}

void IrkRiserAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.addTransform (juce::AffineTransform::scale (scale));

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0a0f5a), W * 0.5f, 60.f, bg, W * 0.5f, 520.f, true));
    g.fillRect (0, 0, W, H);

    for (auto& c : cards)
    {
        const auto r = c.r.toFloat();
        g.setGradientFill (juce::ColourGradient (panel2, 0.f, r.getY(), panel, 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 12.f);
        g.setColour (stroke); g.drawRoundedRectangle (r.reduced (0.5f), 12.f, 1.2f);
        g.setColour (cyan); g.setFont (font (10.5f, true));
        g.drawText (c.title, c.r.getX() + 14, c.r.getY() + 8, c.r.getWidth() - 20, 16, juce::Justification::centredLeft);
        g.setColour (brand.brighter (0.4f));
        g.fillRoundedRectangle ((float) c.r.getX() + 14.f, (float) c.r.getY() + 25.f, 26.f, 2.5f, 1.f);
    }
    g.setColour (dim); g.setFont (font (9.5f, true));
    for (auto& c : captions) g.drawText (c.text, c.x, c.y, c.w, 12, juce::Justification::centredLeft);

    // help bar
    const juce::Rectangle<float> hb (24.f, 792.f, 852.f, 30.f);
    g.setColour (juce::Colour (0xff070b30)); g.fillRoundedRectangle (hb, 9.f);
    g.setColour (stroke); g.drawRoundedRectangle (hb.reduced (0.5f), 9.f, 1.f);
    g.setColour (cyan); g.fillRoundedRectangle (hb.getX() + 10.f, hb.getY() + 8.f, 3.f, 14.f, 1.5f);
    g.setColour (text); g.setFont (font (11.5f, true));
    g.drawText (helpText, (int) hb.getX() + 22, (int) hb.getY(), 700, 30, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (font (9.f, true));
    g.drawText ("IRK RISER v0.2", (int) hb.getRight() - 120, (int) hb.getY(), 110, 30, juce::Justification::centredRight);
}

void IrkRiserAudioProcessorEditor::timerCallback()
{
    applyMode();
    live.tick();
    header.energy = live.energy();
    header.repaint();
    live.repaint();

    const auto v = proc.uiVersion.load();
    const bool cap = proc.isCapturing(), prev = proc.isPreviewing();
    if (v != lastVersion) { lastVersion = v; wave.refresh(); }
    else wave.repaint();

    captureBtn.setButtonText (cap ? "STOP  " + juce::String (proc.captureSeconds(), 1) + " s" : "CAPTURE");
    captureBtn.setColour (juce::TextButton::buttonColourId, cap ? hot : accent);
    previewBtn.setButtonText (prev ? "STOP" : "PREVIEW");
    previewBtn.setColour (juce::TextButton::buttonColourId, prev ? juce::Colour (0xffb8862a) : juce::Colour (0xff1c8f6a));
    previewBtn.setEnabled (proc.hasOutput());
    dragBtn.repaint();
    bpmBox.repaint();
    presetSel.repaint();
}
