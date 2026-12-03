#include "PluginEditor.h"
#include "Presets.h"

using namespace irkui;

// ================================================================================================
// Look & feel
// ================================================================================================
IrkLookAndFeel::IrkLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0a1230));
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
}

void IrkLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s)
{
    auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (5.f);
    const float rad = std::min (r.getWidth(), r.getHeight()) * 0.5f;
    const auto c = r.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool hot_ = s.isMouseOverOrDragging();

    juce::Path track; track.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, a1, true);
    g.setColour (stroke);
    g.strokePath (track, juce::PathStrokeType (3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val; val.addCentredArc (c.x, c.y, rad, rad, 0.f, a0, std::max (a0 + 0.001f, ang), true);
    g.setColour (accent.withAlpha (hot_ ? 0.45f : 0.28f));
    g.strokePath (val, juce::PathStrokeType (8.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill (juce::ColourGradient (accent, c.x - rad, c.y + rad, cyan, c.x + rad, c.y - rad, false));
    g.strokePath (val, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float br = rad - 7.f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff22306a), c.x, c.y - br, juce::Colour (0xff0a1128), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.f, br * 2.f);
    g.setColour (hot_ ? cyan.withAlpha (0.8f) : stroke.brighter (0.3f));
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
    g.setColour (on ? accent : juce::Colour (0xff141f45));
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
    g.setColour (c.withAlpha (0.35f));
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
    g.setColour (juce::Colour (0xff0a1230));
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
// Knob
// ================================================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& title,
            std::function<juce::String (double)> fmt)
{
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
    value.setFont (font (11.f, true));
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

// ================================================================================================
// Segmented / ArrowSelector / PresetSelector / BpmBox
// ================================================================================================
Segmented::Segmented (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::StringArray l)
    : labels (std::move (l)), param (apvts.getParameter (id))
{
    att = std::make_unique<juce::ParameterAttachment> (*param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr);
    att->sendInitialUpdate();
}

void Segmented::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff0a1230)); g.fillRoundedRectangle (r, 9.f);
    g.setColour (stroke); g.drawRoundedRectangle (r, 9.f, 1.2f);
    const float sw = r.getWidth() / (float) labels.size();
    for (int i = 0; i < labels.size(); ++i)
    {
        auto seg = juce::Rectangle<float> (r.getX() + sw * (float) i, r.getY(), sw, r.getHeight()).reduced (2.f);
        if (i == index)
        {
            g.setGradientFill (juce::ColourGradient (accent.brighter (0.2f), 0.f, seg.getY(), accent.darker (0.3f), 0.f, seg.getBottom(), false));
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
    g.setColour (juce::Colour (0xcc0a1230)); g.fillRoundedRectangle (r, 8.f);
    g.setColour (stroke.brighter (0.2f)); g.drawRoundedRectangle (r, 8.f, 1.1f);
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

void PresetSelector::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff0a1230)); g.fillRoundedRectangle (r, 10.f);
    g.setColour (stroke.brighter (0.2f)); g.drawRoundedRectangle (r, 10.f, 1.2f);
    g.setColour (dim); g.setFont (font (8.5f, true));
    g.drawText ("PRESET", 0, 3, getWidth(), 10, juce::Justification::centred);
    g.setColour (cyan); g.setFont (font (15.f, true));
    g.drawText ("<", 0, 0, 30, getHeight(), juce::Justification::centred);
    g.drawText (">", getWidth() - 30, 0, 30, getHeight(), juce::Justification::centred);
    g.setColour (juce::Colours::white); g.setFont (font (13.f, true));
    g.drawText (proc.getProgramName (proc.currentPreset), 30, 8, getWidth() - 60, getHeight() - 8, juce::Justification::centred);
}

void PresetSelector::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 32) proc.stepPreset (-1);
    else if (e.x > getWidth() - 32) proc.stepPreset (1);
    else
    {
        juce::PopupMenu m;
        const auto& l = irkPresets();
        for (size_t i = 0; i < l.size(); ++i) m.addItem ((int) i + 1, l[i].name, true, (int) i == proc.currentPreset);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r > 0) proc.applyPreset (r - 1); });
    }
    repaint();
}

void BpmBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (juce::Colour (0xff0a1230)); g.fillRoundedRectangle (r, 10.f);
    g.setColour (stroke.brighter (0.2f)); g.drawRoundedRectangle (r, 10.f, 1.2f);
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

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::None; moved = false;
    if (! ui.hasTake || ! takeLane().contains (e.position)) return;
    if (std::abs (e.position.x - sampleToX (ui.selA)) <= 9.f) drag = Drag::A;
    else if (std::abs (e.position.x - sampleToX (ui.selB)) <= 9.f) drag = Drag::B;
    else { drag = Drag::New; anchor = xToSample (e.position.x); }
}

void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::None) return;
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
    repaint();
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
    repaint();
}

void WaveView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (panel2, 0.f, 0.f, juce::Colour (0xff070d22), 0.f, b.getBottom(), false));
    g.fillRoundedRectangle (b, 14.f);
    g.setColour (stroke); g.drawRoundedRectangle (b.reduced (0.5f), 14.f, 1.3f);

    g.setFont (font (9.5f, true)); g.setColour (dim);
    g.drawText ("INPUT  -  CLICK A WORD OR DRAG A REGION", 18, 9, 320, 14, juce::Justification::centredLeft);
    g.drawText ("OUTPUT", 18, 118, 80, 14, juce::Justification::centredLeft);

    const auto tl = takeLane(), ol = outLane();
    g.setColour (juce::Colour (0xff050a1c)); g.fillRoundedRectangle (tl, 9.f); g.fillRoundedRectangle (ol, 9.f);
    g.setColour (stroke.withAlpha (0.8f)); g.drawRoundedRectangle (tl, 9.f, 1.f); g.drawRoundedRectangle (ol, 9.f, 1.f);

    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;

    // ---- take lane
    if (proc.isCapturing())
    {
        const float pulse = 0.5f + 0.5f * (float) std::sin (t * 6.0);
        const auto c = tl.getCentre();
        g.setColour (hot.withAlpha (0.25f + 0.25f * pulse)); g.drawEllipse (c.x - 24.f, c.y - 24.f, 48.f, 48.f, 7.f);
        g.setColour (hot); g.drawEllipse (c.x - 24.f, c.y - 24.f, 48.f, 48.f, 2.5f);
        g.setFont (font (11.f, true));
        g.drawText ("RECORDING  " + juce::String (proc.captureSeconds(), 1) + " s  -  press STOP when the take is done",
                    tl.toNearestInt().withTrimmedTop (62), juce::Justification::centred);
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
            g.setColour (inSel ? juce::Colour (0xffe6f0ff) : inWord ? juce::Colour (0xff6f8fd6) : juce::Colour (0xff27386d));
            const float x = tl.getX() + colW * (float) c;
            const float y0 = cy - ui.takeMax[(size_t) c] / mxAbs * half, y1 = cy - ui.takeMin[(size_t) c] / mxAbs * half;
            g.fillRect (x, y0, std::max (1.f, colW), std::max (1.f, y1 - y0));
        }
        for (auto& w : ui.words)
        {
            if (w.a >= ui.selA && w.b <= ui.selB) continue;
            g.setColour (accent.withAlpha (0.45f));
            g.drawRoundedRectangle (sampleToX (w.a), tl.getY() + 4.f, std::max (3.f, sampleToX (w.b) - sampleToX (w.a)), tl.getHeight() - 8.f, 5.f, 1.f);
        }
        const float x0 = sampleToX (ui.selA), x1 = sampleToX (ui.selB);
        const auto sel = juce::Rectangle<float> (x0, tl.getY() + 2.f, std::max (4.f, x1 - x0), tl.getHeight() - 4.f);
        g.setColour (accent.withAlpha (0.16f)); g.fillRoundedRectangle (sel, 6.f);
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
        g.setColour (accent.withAlpha (0.18f));
        g.strokePath (p, juce::PathStrokeType (5.f));
        g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.55f), ol.getX(), 0.f, cyan, ol.getRight(), 0.f, false));
        g.fillPath (p);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.strokePath (p, juce::PathStrokeType (1.f));

        const float f = proc.previewFraction();
        if (f >= 0.f)
        {
            const float px = ol.getX() + f * ol.getWidth();
            g.setColour (juce::Colours::white.withAlpha (0.25f)); g.fillRect (px - 3.f, ol.getY() + 2.f, 6.f, ol.getHeight() - 4.f);
            g.setColour (juce::Colours::white); g.fillRect (px - 0.75f, ol.getY() + 2.f, 1.5f, ol.getHeight() - 4.f);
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
    g.setColour (juce::Colour (0xff0a1230)); g.fillRoundedRectangle (r, 10.f);
    g.setColour (c.withAlpha (ok ? 0.9f : 0.5f)); g.drawRoundedRectangle (r, 10.f, 1.6f);
    g.setColour (ok ? juce::Colours::white : dim); g.setFont (font (12.5f, true));
    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xe2\x87\xa9  DRAG TO DAW")), getLocalBounds(), juce::Justification::centred);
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
// Editor
// ================================================================================================
static juce::String pctText (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }

IrkRiserAudioProcessorEditor::IrkRiserAudioProcessorEditor (IrkRiserAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), wave (p), bpmBox (p), presetSel (p),
      modeSel (p.apvts, ids::mode, { "RISER", "STUTTERS" }),
      monitorSel (p.apvts, ids::monitor, { "VOX ONLY", "WITH BEAT", "BEFORE / AFTER" }),
      typeSel (p.apvts, ids::type), dragBtn (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);

    auto& A = proc.apvts;
    auto fmtPct = [] (double v) { return pctText (v); };
    kPitch = std::make_unique<Knob> (A, ids::pitch, "PITCH RISE", [] (double v) { return "+" + juce::String (v, 1) + " st"; });
    kSweep = std::make_unique<Knob> (A, ids::sweep, "SWEEP", fmtPct);
    kNoise = std::make_unique<Knob> (A, ids::noise, "NOISE", fmtPct);
    kBuild = std::make_unique<Knob> (A, ids::build, "BUILD", fmtPct);
    kSize = std::make_unique<Knob> (A, ids::size, "SIZE", fmtPct);
    kTone = std::make_unique<Knob> (A, ids::tone, "TONE", [] (double v) { return v < 0.34 ? juce::String ("Dark ") + juce::String (juce::roundToInt (v * 100)) : v > 0.66 ? juce::String ("Bright ") + juce::String (juce::roundToInt (v * 100)) : juce::String ("Warm ") + juce::String (juce::roundToInt (v * 100)); });
    kWidth = std::make_unique<Knob> (A, ids::width, "WIDTH", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; });
    kTremDepth = std::make_unique<Knob> (A, ids::tremDepth, "DEPTH", fmtPct);
    kTremAccel = std::make_unique<Knob> (A, ids::tremAccel, "ACCEL", fmtPct);
    kPhaserMix = std::make_unique<Knob> (A, ids::phaserMix, "MIX", fmtPct);
    kChorusMix = std::make_unique<Knob> (A, ids::chorusMix, "MIX", fmtPct);
    kLowCut = std::make_unique<Knob> (A, ids::lowCut, "LOW CUT", [] (double v) { return juce::String (juce::roundToInt (v)) + " Hz"; });
    kLevel = std::make_unique<Knob> (A, ids::level, "LEVEL", [] (double v) { return juce::String (v, 1) + " dB"; });
    kRepeats = std::make_unique<Knob> (A, ids::repeats, "REPEATS", [] (double v) { return juce::String (juce::roundToInt (v)); });
    kFade = std::make_unique<Knob> (A, ids::fadeIn, "FADE IN", fmtPct);
    kPan = std::make_unique<Knob> (A, ids::pan, "PAN", fmtPct);
    kRevLevel = std::make_unique<Knob> (A, ids::revLevel, "LEVEL", fmtPct);

    for (auto* k : { kPitch.get(), kSweep.get(), kNoise.get(), kBuild.get(), kSize.get(), kTone.get(), kWidth.get(), kTremDepth.get(),
                     kTremAccel.get(), kPhaserMix.get(), kChorusMix.get(), kLowCut.get(), kLevel.get(), kRepeats.get(), kFade.get(),
                     kPan.get(), kRevLevel.get() })
        content.addAndMakeVisible (*k);

    auto setupCombo = [&] (juce::ComboBox& cb, const juce::String& id, std::unique_ptr<CA>& att)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (A.getParameter (id))) cb.addItemList (c->choices, 1);
        content.addAndMakeVisible (cb);
        att = std::make_unique<CA> (A, id, cb);
    };
    setupCombo (lengthBox, ids::length, aLength);
    setupCombo (tremRateBox, ids::tremRate, aTremRate);
    setupCombo (rateBox, ids::rate, aRate);

    auto setupToggle = [&] (juce::ToggleButton& b, const juce::String& id, std::unique_ptr<BA>& att)
    {
        content.addAndMakeVisible (b);
        att = std::make_unique<BA> (A, id, b);
    };
    setupToggle (loopBtn, ids::loop, aLoop);
    setupToggle (hostBtn, ids::bpmAuto, aHost);
    setupToggle (dryBtn, ids::dryEnd, aDry);
    setupToggle (tremBtn, ids::tremOn, aTrem);
    setupToggle (phaserBtn, ids::phaserOn, aPhaser);
    setupToggle (chorusBtn, ids::chorusOn, aChorus);
    setupToggle (reverseBtn, ids::reverse, aReverse);
    setupToggle (accelBtn, ids::accel, aAccel);

    for (auto* c : std::initializer_list<juce::Component*> { &wave, &bpmBox, &presetSel, &modeSel, &monitorSel, &typeSel, &dragBtn,
                                                              &captureBtn, &previewBtn, &clearBtn })
        content.addAndMakeVisible (*c);

    captureBtn.onClick = [this] { if (proc.isCapturing()) proc.stopCapture(); else proc.startCapture(); };
    previewBtn.onClick = [this] { if (proc.isPreviewing()) proc.stopPreview(); else proc.startPreview(); };
    clearBtn.onClick = [this] { proc.clearTake(); };
    captureBtn.setColour (juce::TextButton::buttonColourId, accent);
    previewBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c8f6a));
    clearBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a2550));
    captureBtn.setTooltip ("Press, play your vocal in the DAW, press again to stop. The plugin finds the words for you.");

    setResizable (true, true);
    setResizeLimits (560, 518, 1400, 1295);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setSize (W, H);

    lastStutter = ! stutterMode();   // force first layout
    applyMode();
    startTimerHz (30);
}

IrkRiserAudioProcessorEditor::~IrkRiserAudioProcessorEditor()
{
    stopTimer();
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

void IrkRiserAudioProcessorEditor::applyMode()
{
    const bool st = stutterMode();
    if (st == lastStutter) return;
    lastStutter = st;
    for (auto* c : std::initializer_list<juce::Component*> { kPitch.get(), kSweep.get(), kNoise.get(), kBuild.get(), kWidth.get(), &lengthBox, &dryBtn, &typeSel })
        c->setVisible (! st);
    for (auto* c : std::initializer_list<juce::Component*> { kRepeats.get(), kFade.get(), kPan.get(), kRevLevel.get(), &rateBox, &reverseBtn, &accelBtn })
        c->setVisible (st);
    layoutControls();
    repaint();
}

void IrkRiserAudioProcessorEditor::layoutControls()
{
    const bool st = lastStutter;
    cards.clear(); captions.clear();

    content.setBounds (0, 0, W, H);
    modeSel.setBounds (250, 24, 150, 28);
    bpmBox.setBounds (412, 16, 66, 42);
    hostBtn.setBounds (484, 26, 62, 22);
    presetSel.setBounds (552, 16, 224, 42);

    wave.setBounds (24, 72, 752, 248);
    typeSel.setBounds (24 + 752 / 2 - 120, 76, 240, 24);

    captureBtn.setBounds (24, 332, 140, 38);
    previewBtn.setBounds (172, 332, 120, 38);
    loopBtn.setBounds (302, 341, 62, 22);
    clearBtn.setBounds (366, 332, 58, 38);
    monitorSel.setBounds (434, 336, 190, 30);
    dragBtn.setBounds (634, 332, 142, 38);

    const int y1 = 384, h1 = 162, y2 = 556, h2 = 152;
    cards.push_back ({ st ? "STUTTER" : "RISER", { 24, y1, 500, h1 }, -1 });
    cards.push_back ({ "REVERB", { 536, y1, 240, h1 }, -1 });
    cards.push_back ({ "TREMOLO", { 24, y2, 300, h2 }, -1 });
    cards.push_back ({ "PHASER  /  CHORUS", { 336, y2, 240, h2 }, -1 });
    cards.push_back ({ "OUTPUT", { 588, y2, 188, h2 }, -1 });

    const int ky = y1 + 34;
    lengthBox.setBounds (36, y1 + 52, 120, 26);
    rateBox.setBounds (36, y1 + 52, 120, 26);
    captions.push_back ({ st ? "STUTTER RATE" : "LENGTH", 38, y1 + 36, 110, -1 });
    kPitch->setBounds (170, ky, 68, 94); kSweep->setBounds (244, ky, 68, 94); kNoise->setBounds (318, ky, 68, 94); kBuild->setBounds (392, ky, 68, 94);
    kRepeats->setBounds (170, ky, 68, 94); kFade->setBounds (244, ky, 68, 94); kPan->setBounds (318, ky, 68, 94);
    dryBtn.setBounds (36, y1 + 100, 150, 22);
    reverseBtn.setBounds (36, y1 + 92, 110, 22);
    accelBtn.setBounds (36, y1 + 118, 110, 22);

    kSize->setBounds (546, ky, 68, 94); kTone->setBounds (616, ky, 68, 94);
    kWidth->setBounds (686, ky, 68, 94); kRevLevel->setBounds (686, ky, 68, 94);

    tremBtn.setBounds (36, y2 + 34, 80, 22);
    captions.push_back ({ "RATE", 38, y2 + 66, 110, -1 });
    tremRateBox.setBounds (36, y2 + 82, 110, 26);
    kTremDepth->setBounds (170, y2 + 40, 68, 94); kTremAccel->setBounds (244, y2 + 40, 68, 94);

    phaserBtn.setBounds (348, y2 + 34, 100, 22); kPhaserMix->setBounds (350, y2 + 54, 68, 92);
    chorusBtn.setBounds (462, y2 + 34, 100, 22); kChorusMix->setBounds (464, y2 + 54, 68, 92);

    kLowCut->setBounds (602, y2 + 40, 68, 94); kLevel->setBounds (684, y2 + 40, 68, 94);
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

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b1a4a), W * 0.5f, -40.f, bg, W * 0.5f, 360.f, true));
    g.fillRect (0, 0, W, H);

    // logo
    g.setColour (juce::Colours::white); g.setFont (font (34.f, true));
    g.drawText ("IRK", 24, 8, 90, 40, juce::Justification::centredLeft);
    g.setColour (cyan); g.setFont (juce::Font (juce::FontOptions (28.f, juce::Font::italic | juce::Font::bold)));
    g.drawText ("riser", 100, 11, 120, 36, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (font (8.5f, true));
    g.drawText ("IRK.STUDIOS  -  VOCAL RISERS & STUTTERS", 26, 46, 220, 12, juce::Justification::centredLeft);

    for (auto& c : cards)
    {
        const auto r = c.r.toFloat();
        g.setGradientFill (juce::ColourGradient (panel2, 0.f, r.getY(), panel, 0.f, r.getBottom(), false));
        g.fillRoundedRectangle (r, 12.f);
        g.setColour (stroke); g.drawRoundedRectangle (r.reduced (0.5f), 12.f, 1.2f);
        g.setColour (cyan); g.setFont (font (10.5f, true));
        g.drawText (c.title, c.r.getX() + 14, c.r.getY() + 8, c.r.getWidth() - 20, 16, juce::Justification::centredLeft);
        g.setColour (accent.withAlpha (0.8f));
        g.fillRoundedRectangle ((float) c.r.getX() + 14.f, (float) c.r.getY() + 25.f, 26.f, 2.f, 1.f);
    }
    g.setColour (dim); g.setFont (font (9.5f, true));
    for (auto& c : captions) g.drawText (c.text, c.x, c.y, c.w, 12, juce::Justification::centredLeft);

    g.setColour (dim.withAlpha (0.8f)); g.setFont (font (9.f, true));
    g.drawText ("IRK RISER v0.1  -  drag the riser into your playlist, or double-click DRAG TO DAW to save a WAV", 24, 716, W - 48, 14, juce::Justification::centredLeft);
}

void IrkRiserAudioProcessorEditor::timerCallback()
{
    applyMode();
    const auto v = proc.uiVersion.load();
    const bool cap = proc.isCapturing(), prev = proc.isPreviewing();
    if (v != lastVersion) { lastVersion = v; wave.refresh(); }
    else if (cap || prev || proc.isRendering() || ! proc.hasOutput()) wave.repaint();

    captureBtn.setButtonText (cap ? "STOP  " + juce::String (proc.captureSeconds(), 1) + " s" : "CAPTURE");
    captureBtn.setColour (juce::TextButton::buttonColourId, cap ? hot : accent);
    previewBtn.setButtonText (prev ? "STOP" : "PREVIEW");
    previewBtn.setColour (juce::TextButton::buttonColourId, prev ? juce::Colour (0xffb8862a) : juce::Colour (0xff1c8f6a));
    previewBtn.setEnabled (proc.hasOutput());
    dragBtn.repaint();
    bpmBox.repaint();
    presetSel.repaint();
}
