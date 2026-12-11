#include "PluginEditor.h"
#include "Utf8.h"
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

    if (const int ticks = (int) s.getProperties().getWithDefault ("ticks", 0); ticks > 1)
        for (int k = 0; k < ticks; ++k)
        {
            const float tp = (float) k / (float) (ticks - 1), ta = a0 + tp * (a1 - a0);
            const float tx = c.x + std::sin (ta) * (rad + 0.5f), ty = c.y - std::cos (ta) * (rad + 0.5f);
            g.setColour (tp <= pos + 0.001f ? juce::Colours::white : cyan.withAlpha (0.75f));
            g.fillEllipse (tx - 2.2f, ty - 2.2f, 4.4f, 4.4f);
        }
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
    if (b.getProperties().contains ("prominent"))
    {   // big switch: lit electric blue when on, dark with a bright outline when off
        const bool on = b.getToggleState();
        const auto rr = r.reduced (2.f);
        if (on)
        {
            for (int i = 3; i >= 1; --i) { g.setColour (cyan.withAlpha (0.18f / (float) i)); g.fillRoundedRectangle (rr.expanded ((float) i * 1.6f), 9.f); }
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4fe0ff), 0.f, rr.getY(), juce::Colour (0xff1479ff), 0.f, rr.getBottom(), false));
            g.fillRoundedRectangle (rr, 8.f);
            g.setColour (juce::Colours::white); g.drawRoundedRectangle (rr, 8.f, 1.6f);
        }
        else
        {
            g.setColour (juce::Colour (0xff12183f)); g.fillRoundedRectangle (rr, 8.f);
            g.setColour (hl ? juce::Colours::white : juce::Colour (0xff8393e6)); g.drawRoundedRectangle (rr, 8.f, 1.5f);
        }
        g.setColour (on ? juce::Colour (0xff031038) : juce::Colours::white);
        g.setFont (font (13.f, true));
        g.drawText (b.getButtonText(), rr.toNearestInt(), juce::Justification::centred);
        return;
    }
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
    name.setFont (font (14.5f, true));
    name.setColour (juce::Label::textColourId, juce::Colours::white);
    name.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (name);

    value.setJustificationType (juce::Justification::centred);
    value.setFont (font (13.f, true));
    value.setColour (juce::Label::textColourId, juce::Colours::white);
    value.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (value);

    slider.onDragStart = [this] { if (onTouch) onTouch(); };
    slider.onValueChange = [this, fmt] { value.setText (fmt (slider.getValue()), juce::dontSendNotification); };
    slider.onValueChange();
}

void Knob::setTicks (int n) { slider.getProperties().set ("ticks", n); }

void Knob::paint (juce::Graphics& g)
{
    // soft neon glow behind the title so it reads from far away
    g.setFont (font (14.5f, true));
    const auto b = getLocalBounds().removeFromTop (21);
    for (int i = 2; i >= 1; --i)
    {
        g.setColour (cyan.withAlpha (0.16f / (float) i));
        g.drawText (name.getText(), b.expanded (i, i), juce::Justification::centred);
    }
}

void Knob::resized()
{
    auto r = getLocalBounds();
    name.setBounds (r.removeFromTop (21));
    value.setBounds (r.removeFromBottom (20));
    slider.setBounds (r);
}

void TabStrip::paint (juce::Graphics& g)
{
    const int n = std::max (1, labels.size());
    const float tw = (float) getWidth() / (float) n;
    for (int i = 0; i < n; ++i)
    {
        auto r = juce::Rectangle<float> (tw * (float) i, 0.f, tw, (float) getHeight()).reduced (2.f, 0.f);
        const bool on = i == index;
        juce::Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight() + 4.f, 9.f, 9.f, true, true, false, false);
        g.setGradientFill (on ? juce::ColourGradient (brand.brighter (0.3f), 0.f, r.getY(), brand.darker (0.2f), 0.f, r.getBottom(), false)
                              : juce::ColourGradient (juce::Colour (0xff10176a), 0.f, r.getY(), juce::Colour (0xff0a0f45), 0.f, r.getBottom(), false));
        g.fillPath (p);
        g.setColour (on ? cyan : stroke); g.strokePath (p, juce::PathStrokeType (on ? 1.6f : 1.f));
        g.setColour (on ? juce::Colours::white : juce::Colour (0xffb9c8ff)); g.setFont (font (14.f, true));
        g.drawText (labels[i], r.toNearestInt(), juce::Justification::centred);
    }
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
        g.setColour (i == index ? juce::Colours::white : juce::Colour (0xffdbe5ff));
        g.setFont (font (fontSize, true));
        g.drawText (labels[i], seg.toNearestInt(), juce::Justification::centred);
    }
}

void Segmented::mouseDown (const juce::MouseEvent& e)
{
    if (onTouch) onTouch();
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
    const int w = (i % n + n) % n;
    if (onPick) { onPick (w); return; }
    att->setValueAsCompleteGesture ((float) w);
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
        for (int i = 0; i < choices.size(); ++i)
        {
            for (auto& gp : groups) if (gp.first == i) m.addSectionHeader (gp.second);
            m.addItem (i + 1, choices[i], true, i == index);
        }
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
        if (! proc.favs.empty())
        {
            juce::PopupMenu fm;
            for (size_t i = 0; i < proc.favs.size(); ++i) fm.addItem (20000 + (int) i, proc.favs[i].name, true, (int) i == proc.favMatch());
            m.addSubMenu (U8 ("FAVORITOS (corazón)"), fm, true, nullptr, proc.favMatch() >= 0);
            m.addSeparator();
        }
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
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r) { if (r >= 20000) proc.applyFav (r - 20000); else if (r > 0) proc.applyPreset (r - 1); });
    }
    repaint();
}

void PresetSelector::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.001f) { proc.stepPreset (w.deltaY > 0 ? -1 : 1); repaint(); }
}

const juce::Colour kHeart (0xffff3d8b);

juce::Path heartPath (juce::Rectangle<float> r)
{
    juce::Path p;
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    p.startNewSubPath (x + w * 0.5f, y + h * 0.95f);
    p.cubicTo (x - w * 0.18f, y + h * 0.55f, x + w * 0.02f, y - h * 0.06f, x + w * 0.5f, y + h * 0.30f);
    p.cubicTo (x + w * 0.98f, y - h * 0.06f, x + w * 1.18f, y + h * 0.55f, x + w * 0.5f, y + h * 0.95f);
    p.closeSubPath();
    return p;
}

void HeartButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.f);
    const bool on = proc.favMatch() >= 0;
    const auto since = juce::Time::getMillisecondCounter() - proc.favPopAt.load();
    const float pop = since < 450 ? 1.f - (float) since / 450.f : 0.f;
    g.setColour (juce::Colour (0xd0070b30)); g.fillRoundedRectangle (r, 11.f);
    if (on) for (int i = 3; i >= 1; --i) { g.setColour (kHeart.withAlpha (0.16f / (float) i + 0.1f * pop)); g.fillRoundedRectangle (r.expanded ((float) i * 1.5f), 12.f); }
    g.setColour (on ? kHeart : (hover ? kHeart.withAlpha (0.9f) : kHeart.withAlpha (0.55f)));
    g.drawRoundedRectangle (r, 11.f, hover || on ? 1.8f : 1.3f);
    const float s = 22.f + 8.f * pop + (hover ? 2.f : 0.f);
    auto hp = heartPath (r.withSizeKeepingCentre (s, s * 0.92f));
    if (on) { g.setColour (kHeart); g.fillPath (hp); g.setColour (juce::Colours::white.withAlpha (0.35f)); g.strokePath (hp, juce::PathStrokeType (1.2f)); }
    else { g.setColour (hover ? juce::Colours::white : kHeart.brighter (0.2f)); g.strokePath (hp, juce::PathStrokeType (2.f)); }
}

void FavBar::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2.f);
    const int n = (int) proc.favs.size();
    const int m = proc.favMatch();
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float pulse = 0.5f + 0.5f * (float) std::sin (t * (m >= 0 ? 4.0 : 2.0));
    if (n > 0) for (int i = 3; i >= 1; --i) { g.setColour (kHeart.withAlpha ((0.08f + 0.12f * pulse * (m >= 0 ? 1.f : 0.5f)) / (float) i)); g.fillRoundedRectangle (r.expanded ((float) i * 1.2f), 11.f); }
    g.setGradientFill (juce::ColourGradient (kHeart.withAlpha (m >= 0 ? 0.8f : (hover ? 0.6f : 0.42f)), r.getX(), r.getY(), juce::Colour (0xff1a0a3a), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (m >= 0 ? juce::Colours::white.withAlpha (0.9f) : kHeart.brighter (0.25f).withAlpha (hover ? 1.f : 0.85f));
    g.drawRoundedRectangle (r, 10.f, m >= 0 ? 2.2f : 1.5f);

    const float hs = 22.f + (n > 0 ? 2.f * pulse : 0.f);
    auto hp = heartPath (juce::Rectangle<float> (r.getX() + 34.f - hs * 0.5f + 8.f, r.getCentreY() - hs * 0.46f, hs, hs * 0.92f));
    g.setColour (juce::Colours::white); g.fillPath (hp);
    g.setColour (kHeart.withAlpha (0.9f)); g.strokePath (hp, juce::PathStrokeType (1.4f));

    g.setColour (juce::Colours::white); g.setFont (font (14.f, true));
    g.drawText (U8 ("MIS FAVORITOS") + (n > 0 ? "  (" + juce::String (n) + ")" : juce::String()), (int) r.getX() + 66, (int) r.getY() + 3, 260, 16, juce::Justification::centredLeft);
    g.setFont (font (11.5f, true));
    g.setColour (juce::Colour (0xffffdbe9));
    juce::String sub = n == 0 ? U8 ("pulsa el corazón de arriba para guardar el sonido que te gusta")
                              : (m >= 0 ? proc.favs[(size_t) m].name + "   " + juce::String (m + 1) + "/" + juce::String (n)
                                        : U8 ("clic para ver tu lista  -  < > para pasar de uno a otro"));
    g.drawText (sub, (int) r.getX() + 66, (int) r.getY() + 19, getWidth() - 66 - 40, 14, juce::Justification::centredLeft, true);
    if (n > 0)
    {
        g.setColour (juce::Colours::white); g.setFont (font (20.f, true));
        g.drawText ("<", 0, 0, 24, getHeight(), juce::Justification::centred);
        g.drawText (">", getWidth() - 24, 0, 24, getHeight(), juce::Justification::centred);
    }
}

void FavBar::mouseDown (const juce::MouseEvent& e)
{
    const int n = (int) proc.favs.size();
    if (n == 0) return;
    if (e.x < 24) { proc.stepFav (-1); repaint(); return; }
    if (e.x > getWidth() - 24) { proc.stepFav (1); repaint(); return; }
    juce::PopupMenu m, del;
    for (int i = 0; i < n; ++i)
    {
        m.addItem (i + 1, proc.favs[(size_t) i].name, true, i == proc.favMatch());
        del.addItem (1000 + i, proc.favs[(size_t) i].name);
    }
    m.addSeparator();
    m.addSubMenu ("Quitar de favoritos", del);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r)
    {
        if (r >= 1000) proc.removeFav (r - 1000);
        else if (r > 0) proc.applyFav (r - 1);
        repaint();
    });
}

void FavBar::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.001f) { proc.stepFav (w.deltaY > 0 ? -1 : 1); repaint(); }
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

QuickStyle::QuickStyle (IrkRiserAudioProcessor& p, const juce::String& t, std::vector<juce::String> c, juce::Colour cl, int g)
    : proc (p), title (t), cats (std::move (c)), col (cl), glyph (g)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    setHelp (*this, U8 ("ACCESO RÁPIDO: pulsa el cuadro para cargar un preset de este estilo (se oye al instante). Con < > cambias de preset dentro del estilo. La rueda del mouse también."));
}

int QuickStyle::firstIndex() const
{
    const int n = (int) irkPresets().size();
    for (int i = 0; i < n; ++i) if (proc.presetInCats (i, cats)) return i;
    return 0;
}

void QuickStyle::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2.f);
    const bool active = proc.presetInCats (proc.currentPreset, cats);
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float pulse = 0.5f + 0.5f * (float) std::sin (t * 3.0);
    if (active)
        for (int i = 3; i >= 1; --i) { g.setColour (col.withAlpha ((0.12f + 0.12f * pulse) / (float) i)); g.fillRoundedRectangle (r.expanded ((float) i * 1.2f), 11.f); }
    g.setGradientFill (juce::ColourGradient (col.withAlpha (active ? 0.75f : (hover ? 0.55f : 0.38f)), r.getX(), r.getY(),
                                             juce::Colour (0xff070b30), r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (active ? juce::Colours::white.withAlpha (0.9f) : col.brighter (0.3f).withAlpha (hover ? 1.f : 0.8f));
    g.drawRoundedRectangle (r, 10.f, active ? 2.2f : 1.5f);

    // little drawing of the style
    const auto gb = juce::Rectangle<float> (r.getX() + 24.f, r.getY() + 9.f, 30.f, r.getHeight() - 18.f);
    juce::Path p;
    const int N = 40;
    for (int i = 0; i <= N; ++i)
    {
        const float u = (float) i / (float) N;
        float v = 0.f;
        switch (glyph)
        {
            case 0: v = std::pow (u, 2.2f); break;                                                         // rise
            case 1: v = 0.5f + 0.45f * std::sin (u * 12.5f) * (0.4f + 0.6f * u); break;                    // pump
            case 2: v = ((int) (u * 6.f) + 1) / 6.f; break;                                                // stutter build (steps)
            case 3: v = std::sin (u * 14.f) > 0.f ? 0.95f : 0.1f; break;                                   // gated (square)
            case 6: v = 0.12f + 0.8f * std::floor (6.f * (1.f - std::sqrt (1.f - u * 0.999f))) / 5.f; break;      // pitch ladder up
            case 7: v = 0.92f - 0.8f * std::floor (6.f * (1.f - std::sqrt (1.f - u * 0.999f))) / 5.f; break;     // pitch ladder down
            case 5: { const float ph = 5.5f * (1.f - (1.f - u) * (1.f - u)); v = 0.5f + 0.45f * std::sin (ph * 6.2831853f) * (1.f - 0.5f * u); break; }   // tape stop (slowing wave)
            default: { const float f = std::fmod (u * 4.f, 1.f); v = f < 0.45f ? 0.9f : 0.12f; break; }    // stutters (blips)
        }
        const float x = gb.getX() + u * gb.getWidth(), y = gb.getBottom() - v * gb.getHeight();
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (juce::Colours::white.withAlpha (0.95f));
    g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (juce::Colours::white); g.setFont (font (13.f, true));
    g.drawText (title, (int) r.getX() + 62, (int) r.getY() + 4, getWidth() - 62 - 26, 18, juce::Justification::centredLeft, true);
    g.setFont (font (11.5f, true));
    g.setColour (active ? juce::Colours::white : juce::Colour (0xffdbe5ff));
    const auto& l = irkPresets();
    juce::String sub = U8 ("pulsa para probar");
    if (active)
    {
        int pos = 0, tot = 0;
        for (int i = 0; i < (int) l.size(); ++i) if (proc.presetInCats (i, cats)) { ++tot; if (i <= proc.currentPreset) pos = tot; }
        sub = juce::String (l[(size_t) proc.currentPreset].name) + "   " + juce::String (pos) + "/" + juce::String (tot);
    }
    g.drawText (sub, (int) r.getX() + 62, (int) r.getY() + 22, getWidth() - 62 - 26, 16, juce::Justification::centredLeft, true);

    g.setColour (juce::Colours::white); g.setFont (font (22.f, true));
    g.setFont (font (20.f, true));
    g.drawText ("<", 0, 0, 24, getHeight(), juce::Justification::centred);
    g.drawText (">", getWidth() - 24, 0, 24, getHeight(), juce::Justification::centred);
}

void QuickStyle::mouseDown (const juce::MouseEvent& e)
{
    if (e.x < 24) proc.stepInGroup (cats, -1);
    else if (e.x > getWidth() - 24) proc.stepInGroup (cats, 1);
    else proc.applyPreset (proc.presetInCats (proc.currentPreset, cats) ? proc.currentPreset : firstIndex());
    repaint();
}

void QuickStyle::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    if (std::abs (w.deltaY) > 0.001f) { proc.stepInGroup (cats, w.deltaY > 0 ? -1 : 1); repaint(); }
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

void BpmBox::mouseDrag (const juce::MouseEvent& e) { if (e.getDistanceFromDragStart() < 4) return; setBpm (std::round ((startBpm - e.getDistanceFromDragStartY() * 0.5) * 10.0) / 10.0); }
void BpmBox::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) { if (proc.apvts.getRawParameterValue (ids::bpmAuto)->load() > 0.5f) return; setBpm (proc.effectiveBpm() + (w.deltaY > 0 ? 1.0 : -1.0)); }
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
        g.drawText ("RISERS  Y  STUTTERS  DE  VOZ", tr.getX() + 2, 52, 190, 12, juce::Justification::centredLeft);
    }
    g.setFont (font (11.f, true));
    g.setColour (cyan.withAlpha (0.25f)); g.drawText ("PRESETS COMPLETOS  (cambian todo el sonido)", 560, 1, 320, 15, juce::Justification::centredRight);
    g.setColour (juce::Colours::white);   g.drawText ("PRESETS COMPLETOS  (cambian todo el sonido)", 560, 1, 320, 14, juce::Justification::centredRight);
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
WaveView::WaveView (IrkRiserAudioProcessor& p) : proc (p)
{
    for (auto* b : { &zoomInBtn, &zoomOutBtn, &zoomFitBtn, &autoSelBtn, &pieceBtn }) addAndMakeVisible (*b);
    pieceBtn.onClick = [this] { proc.playPiece(); };
    setHelp (pieceBtn, U8 ("ESCUCHAR TROZO: oyes solo la parte seleccionada de tu toma, sin riser. También: doble clic sobre la toma, o ESPACIO con el mouse encima de la toma."));
    autoSelBtn.setButtonText (U8 ("SELECCIÓN AUTO"));
    zoomInBtn.onClick = [this] { ui = proc.getUi(); zoomBy (0.5); };
    zoomOutBtn.onClick = [this] { ui = proc.getUi(); zoomBy (2.0); };
    zoomFitBtn.onClick = [this] { zoomFit(); };
    autoSelBtn.onClick = [this] { proc.resetSelection(); ui = proc.getUi(); repaint(); };
    setHelp (zoomInBtn, U8 ("ZOOM +: acerca la vista a tu selección para elegir con precisión un trozo chiquito. Rueda del mouse = mover, Ctrl + rueda = zoom, clic derecho + arrastrar = mover."));
    setHelp (zoomOutBtn, U8 ("ZOOM -: aleja la vista."));
    setHelp (zoomFitBtn, U8 ("TODO: muestra la toma completa."));
    setHelp (autoSelBtn, U8 ("SELECCIÓN AUTO: vuelve a la palabra que el plugin elige solo, después de haber elegido a mano."));
}

void WaveView::resized()
{
    const int y = 5, h = 18, w = getWidth();
    autoSelBtn.setBounds (w - 10 - 132, y, 132, h);
    zoomInBtn.setBounds (w - 10 - 132 - 6 - 30, y, 30, h);
    zoomOutBtn.setBounds (w - 10 - 132 - 6 - 30 - 4 - 30, y, 30, h);
    zoomFitBtn.setBounds (w - 10 - 132 - 6 - 30 - 4 - 30 - 4 - 46, y, 46, h);
    pieceBtn.setBounds (w - 10 - 132 - 6 - 30 - 4 - 30 - 4 - 46 - 6 - 124, y, 124, h);
}

void WaveView::refresh()
{
    ui = proc.getUi();
    pieceBtn.setButtonText (proc.isPiecePlaying() ? "PARAR TROZO" : "ESCUCHAR TROZO");
    if (ui.takeLen != lastTakeLen) { lastTakeLen = ui.takeLen; v0 = v1 = 0.0; }
    repaint();
}

// the take lane shows take samples from a to b (a < 0 is the lead-in space the riser needs before the take)
void WaveView::viewRange (double& a, double& b) const
{
    if (zoomed()) { a = v0; b = v1; }
    else { a = -(double) ui.out.pre; b = (double) ui.takeLen; }
    if (b <= a) b = a + 1.0;
}

void WaveView::clampView()
{
    if (! zoomed()) return;
    const double lo = -(double) ui.out.pre, hi = (double) ui.takeLen;
    double len = std::min (v1 - v0, hi - lo);
    v0 = juce::jlimit (lo, hi - len, v0);
    v1 = v0 + len;
    if (len >= (hi - lo) * 0.999) v0 = v1 = 0.0;
}

void WaveView::zoomFit() { v0 = v1 = 0.0; repaint(); }

void WaveView::zoomBy (double factor, double centre)
{
    if (! ui.hasTake || ui.takeLen == 0) return;
    double a, b; viewRange (a, b);
    const double lo = -(double) ui.out.pre, hi = (double) ui.takeLen;
    const double minLen = std::max (256.0, 0.05 * (ui.sr > 0 ? ui.sr : 44100.0));
    const double len = juce::jlimit (minLen, hi - lo, (b - a) * factor);
    if (centre < -1e17 || (centre == -1.0 && factor >= 1.0)) centre = 0.5 * (a + b);
    if (centre == -1.0) centre = 0.5 * ((double) ui.selA + (double) ui.selB);
    v0 = centre - len * 0.5; v1 = v0 + len;
    if (len >= (hi - lo) * 0.999) { zoomFit(); return; }
    clampView();
    repaint();
}

void WaveView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! ui.hasTake || ! takeLane().expanded (10.f, 4.f).contains (e.position)) return;
    if (e.mods.isCtrlDown() || e.mods.isCommandDown())
    {
        const double c = (double) xToSample (e.position.x);
        zoomBy (w.deltaY > 0 ? 0.8 : 1.25, c);
    }
    else if (zoomed())
    {
        const double len = v1 - v0;
        const double d = -((double) w.deltaY + (double) w.deltaX) * 0.35 * len;
        v0 += d; v1 += d; clampView(); repaint();
    }
}

float WaveView::sampleToX (size_t smp) const
{
    const auto l = takeLane();
    double a, b; viewRange (a, b);
    return l.getX() + (float) (((double) smp - a) / (b - a)) * l.getWidth();
}

size_t WaveView::xToSample (float x) const
{
    const auto l = takeLane();
    double a, b; viewRange (a, b);
    const double f = juce::jlimit (0.0, 1.0, (double) ((x - l.getX()) / l.getWidth()));
    return (size_t) juce::jlimit (0.0, (double) ui.takeLen, a + f * (b - a));
}

void WaveView::seekTo (float x)
{
    const auto l = outLane();
    proc.seekPreview ((x - l.getX()) / l.getWidth());
}

void WaveView::seekRiser (float x)
{
    if (ui.out.layers.empty() || ui.out.len == 0) return;
    const auto l = riserLane();
    const int n = (int) ui.out.layers.size();
    const float sw = l.getWidth() / (float) n;
    const int j = juce::jlimit (0, n - 1, (int) ((x - l.getX()) / sw));
    const float frac = juce::jlimit (0.f, 1.f, (x - l.getX() - sw * (float) j) / sw);
    const auto& lv = ui.out.layers[(size_t) j];
    proc.seekPreview ((float) (((double) lv.start + (double) frac * (double) lv.len) / (double) ui.out.len));
}

void WaveView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (ui.hasTake && takeLane().expanded (10.f, 0.f).contains (e.position) && ! e.mods.isAnyModifierKeyDown()) proc.playPiece();
}

void WaveView::mouseMove (const juce::MouseEvent& e)
{
    hoverTake = ui.hasTake && takeLane().expanded (10.f, 0.f).contains (e.position);
    hoverX = (outLane().contains (e.position) && ui.out.len > 0) ? e.position.x : -1.f;
    juce::MouseCursor c = hoverX >= 0.f ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor;
    if (ui.hasTake && takeLane().expanded (10.f, 0.f).contains (e.position))
        c = (std::abs (e.position.x - sampleToX (ui.selA)) <= 14.f || std::abs (e.position.x - sampleToX (ui.selB)) <= 14.f)
                ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::IBeamCursor;
    setMouseCursor (c);
}

void WaveView::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::None; moved = false;
    if (ui.out.len > 0 && outLane().contains (e.position)) { drag = Drag::Seek; seekTo (e.position.x); return; }
    if (ui.out.len > 0 && riserLane().contains (e.position)) { drag = Drag::SeekRiser; seekRiser (e.position.x); return; }
    // the lane is hit-tested a little wider than it is drawn, so the very start / end of the take can be grabbed too
    if (! ui.hasTake || ! takeLane().expanded (10.f, 0.f).contains (e.position)) return;
    if (e.mods.isRightButtonDown() && zoomed()) { drag = Drag::Pan; panStart = v0; return; }
    if (e.mods.isShiftDown() || e.mods.isCtrlDown() || e.mods.isCommandDown())
    {   // shift / ctrl + click: keep several words lit at once
        proc.toggleExtraWord (xToSample (e.position.x));
        ui = proc.getUi();
        return;
    }
    const float xa = sampleToX (ui.selA), xb = sampleToX (ui.selB);
    const float da = std::abs (e.position.x - xa), db = std::abs (e.position.x - xb);
    const float zone = 14.f;                      // wide grab area around each edge
    if (da <= zone && (da <= db || db > zone)) drag = Drag::A;
    else if (db <= zone) drag = Drag::B;
    else { drag = Drag::New; anchor = xToSample (e.position.x); }
}

void WaveView::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::None) return;
    if (drag == Drag::Seek) { seekTo (e.position.x); hoverX = e.position.x; return; }
    if (drag == Drag::SeekRiser) { seekRiser (e.position.x); return; }
    if (drag == Drag::Pan)
    {
        const double len = v1 - v0;
        const double d = -(double) e.getDistanceFromDragStartX() / (double) takeLane().getWidth() * len;
        v0 = panStart + d; v1 = v0 + len; clampView(); repaint();
        return;
    }
    const size_t s = xToSample (e.position.x);
    if (drag == Drag::A) { proc.setSelection (s, ui.selB); }
    else if (drag == Drag::B) { proc.setSelection (ui.selA, s); }
    else
    {
        if (e.getDistanceFromDragStart() < 3) return;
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
    g.drawText ("TOMA  -  CLIC: ELEGIR   /   DOBLE CLIC: ESCUCHAR   /   ARRASTRA: TROZO", 18, 9, 440, 14, juce::Justification::centredLeft);
    g.drawText (U8 ("EJEMPLO  -  TU TOMA COMPLETA CON EL RISER  (CLIC = ESCUCHAR DESDE AHÍ, ESPACIO = PLAY / PAUSA)"), 18, 82, 700, 14, juce::Justification::centredLeft);
    g.drawText (U8 ("SOLO EL RISER  -  SE MUEVE EN VIVO CON EL PUMP"), 18, 156, 440, 14, juce::Justification::centredLeft);

    const auto tl = takeLane(), ol = outLane(), rl = riserLane();
    g.setColour (juce::Colour (0xff03051c)); g.fillRoundedRectangle (tl, 9.f); g.fillRoundedRectangle (ol, 9.f); g.fillRoundedRectangle (rl, 9.f);
    g.setColour (stroke.withAlpha (0.8f)); g.drawRoundedRectangle (tl, 9.f, 1.f); g.drawRoundedRectangle (ol, 9.f, 1.f); g.drawRoundedRectangle (rl, 9.f, 1.f);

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
        g.drawText ("GRABANDO  " + juce::String (proc.captureSeconds(), 1) + " s  -  PARA CUANDO TERMINE LA TOMA",
                    tl.toNearestInt().withTrimmedLeft (30).withTrimmedBottom (tl.getHeight() - 30), juce::Justification::centredLeft);
    }
    else if (! ui.hasTake)
    {
        const auto c = tl.getCentre();
        const float pulse = 0.5f + 0.5f * (float) std::sin (t * 2.0);
        g.setColour (cyan.withAlpha (0.18f + 0.2f * pulse)); g.drawEllipse (c.x - 24.f, c.y - 26.f, 48.f, 48.f, 6.f);
        g.setColour (cyan.withAlpha (0.8f)); g.drawEllipse (c.x - 24.f, c.y - 26.f, 48.f, 48.f, 2.f);
        g.setColour (dim); g.setFont (font (10.5f, true));
        g.drawText (U8 ("GRABAR, DALE PLAY A TU VOZ EN EL DAW, PARAR  -  O ARRASTRA UN AUDIO AQUÍ"), tl.toNearestInt().withTrimmedTop (66), juce::Justification::centred);
    }
    else
    {
        float mxAbs = 1e-4f;
        for (size_t i = 0; i < ui.takeMax.size(); ++i) mxAbs = std::max ({ mxAbs, ui.takeMax[i], -ui.takeMin[i] });
        const float half = tl.getHeight() * 0.5f - 6.f, cy = tl.getCentreY();
        const int cols = (int) ui.takeMax.size();
        double va, vb; viewRange (va, vb);
        g.saveState();
        g.reduceClipRegion (tl.toNearestInt());
        if (cols > 0 && ui.takeLen > 0)
        {
            const double tkLen = (double) ui.takeLen;
            const double perPx = (vb - va) / (double) tl.getWidth();
            for (int px = (int) tl.getX(); px < (int) tl.getRight(); ++px)
            {
                const double s0 = va + (double) (px - tl.getX()) * perPx, s1 = s0 + perPx;
                if (s1 <= 0.0 || s0 >= tkLen) continue;
                const int c0 = juce::jlimit (0, cols - 1, (int) (std::max (0.0, s0) / tkLen * cols));
                const int c1 = juce::jlimit (c0, cols - 1, (int) (std::min (tkLen, s1) / tkLen * cols));
                float hi = -1.f, lo = 1.f;
                for (int c = c0; c <= c1; ++c) { hi = std::max (hi, ui.takeMax[(size_t) c]); lo = std::min (lo, ui.takeMin[(size_t) c]); }
                const size_t smp = (size_t) juce::jlimit (0.0, tkLen, 0.5 * (s0 + s1));
                bool inSel = smp >= ui.selA && smp <= ui.selB, inWord = false, inExtra = false;
                for (auto& w : ui.words) if (smp >= w.a && smp <= w.b) { inWord = true; break; }
                for (auto& w : ui.extras) if (smp >= w.a && smp <= w.b) { inExtra = true; break; }
                g.setColour (inSel ? juce::Colour (0xffe6f0ff) : inExtra ? juce::Colour (0xffc9f4ff) : inWord ? juce::Colour (0xffa8c0ff) : juce::Colour (0xff3a4ca8));
                const float y0 = cy - hi / mxAbs * half, y1 = cy - lo / mxAbs * half;
                g.fillRect ((float) px, y0, 1.f, std::max (1.f, y1 - y0));
            }
        }
        {
            int n = 2;
            for (auto& w : ui.extras)
            {
                const float ex0 = sampleToX (w.a), ex1 = sampleToX (w.b);
                const auto er = juce::Rectangle<float> (ex0, tl.getY() + 2.f, std::max (4.f, ex1 - ex0), tl.getHeight() - 4.f);
                g.setColour (cyan.withAlpha (0.14f)); g.fillRoundedRectangle (er, 6.f);
                g.setColour (cyan.withAlpha (0.9f)); g.drawRoundedRectangle (er, 6.f, 1.4f);
                g.setFont (font (9.f, true));
                g.drawText (juce::String (n++), (int) ex0 + 5, (int) tl.getY() + 4, 20, 12, juce::Justification::topLeft);
            }
        }
        for (auto& w : ui.words)
        {
            if (w.a >= ui.selA && w.b <= ui.selB) continue;
            const auto wr = juce::Rectangle<float> (sampleToX (w.a), tl.getY() + 3.f, std::max (3.f, sampleToX (w.b) - sampleToX (w.a)), tl.getHeight() - 6.f);
            g.setColour (cyan.withAlpha (0.10f)); g.fillRoundedRectangle (wr, 5.f);
            g.setColour (cyan.withAlpha (0.9f)); g.drawRoundedRectangle (wr, 5.f, 1.7f);
        }
        const float x0 = sampleToX (ui.selA), x1 = sampleToX (ui.selB);
        const auto sel = juce::Rectangle<float> (x0, tl.getY() + 2.f, std::max (4.f, x1 - x0), tl.getHeight() - 4.f);
        g.setColour (accent.withAlpha (0.18f)); g.fillRoundedRectangle (sel, 6.f);
        g.setColour (cyan.withAlpha (0.35f)); g.drawRoundedRectangle (sel.expanded (1.5f), 7.f, 3.f);
        g.setColour (cyan); g.drawRoundedRectangle (sel, 6.f, 1.6f);
        g.setFont (font (9.f, true));
        g.drawText ((ui.extras.empty() ? juce::String (U8 ("SELECCIÓN  ")) : juce::String ("1  ")) + juce::String ((double) (ui.selB - ui.selA) / ui.sr, 2) + " s", (int) x0 + 6, (int) tl.getY() + 4, 140, 12, juce::Justification::topLeft);
        {   // playhead of the piece being auditioned
            const long long ps = proc.piecePlaySample();
            if (ps >= 0)
            {
                const float px = sampleToX ((size_t) ps);
                g.setColour (juce::Colours::white); g.fillRect (px - 1.f, tl.getY(), 2.f, tl.getHeight());
            }
        }
        g.restoreState();

        // FL-style clip edges: thick bars with an arrow, easy to see and to grab
        {
            g.saveState();
            g.reduceClipRegion (tl.expanded (8.f, 0.f).toNearestInt());
            auto handle = [&] (float x, bool left)
            {
                if (x < tl.getX() - 8.f || x > tl.getRight() + 8.f) return;
                const float bw = 9.f;
                const auto bar = juce::Rectangle<float> (left ? x - bw + 1.f : x - 1.f, tl.getY() + 1.f, bw, tl.getHeight() - 2.f);
                g.setColour (cyan.withAlpha (0.25f)); g.fillRoundedRectangle (bar.expanded (3.f), 5.f);
                g.setColour (cyan); g.fillRoundedRectangle (bar, 3.f);
                g.setColour (juce::Colour (0xff031038));
                juce::Path ar;
                const float cx = bar.getCentreX(), cyy = bar.getCentreY();
                if (left) ar.addTriangle (cx + 2.5f, cyy - 7.f, cx + 2.5f, cyy + 7.f, cx - 3.f, cyy);
                else      ar.addTriangle (cx - 2.5f, cyy - 7.f, cx - 2.5f, cyy + 7.f, cx + 3.f, cyy);
                g.fillPath (ar);
            };
            handle (x0, true); handle (x1, false);
            g.restoreState();
        }
    }

    // ---- example lane (take + riser) and riser-only lane: both follow the pump knobs live
    const irk::Pump pump = proc.livePump();
    const double sr = ui.sr > 0 ? ui.sr : 44100.0;
    auto winGain = [&] (size_t start, size_t len, double s0, double s1) -> float
    {
        if (! pump.on) return 1.f;
        float m = 0.f; bool any = false;
        for (int k = 0; k < 8; ++k)
        {
            const double smp = s0 + (s1 - s0) * ((double) k + 0.5) / 8.0 - (double) start;
            if (smp < 0.0 || smp >= (double) len) continue;
            any = true;
            m = std::max (m, irk::pumpGain (pump, smp, (double) len, sr));
        }
        return any ? m : 1.f;
    };
    auto drawEnv = [&] (juce::Rectangle<float> r, const std::vector<float>& hi, const std::vector<float>& lo, float mxAbs, float playX)
    {
        const int cols = (int) hi.size();
        if (cols < 2) return;
        const float half = r.getHeight() * 0.5f - 6.f, cy = r.getCentreY();
        juce::Path p;
        for (int c = 0; c < cols; ++c)
        {
            const float x = r.getX() + r.getWidth() * (float) c / (float) (cols - 1);
            const float y = cy - std::max (0.02f, hi[(size_t) c] / mxAbs) * half;
            if (c == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        for (int c = cols - 1; c >= 0; --c)
        {
            const float x = r.getX() + r.getWidth() * (float) c / (float) (cols - 1);
            p.lineTo (x, cy - std::min (-0.02f, lo[(size_t) c] / mxAbs) * half);
        }
        p.closeSubPath();
        auto fillWith = [&] (float a)
        {
            g.setColour (accent.withAlpha (0.2f * a)); g.strokePath (p, juce::PathStrokeType (5.f));
            g.setGradientFill (juce::ColourGradient (brand.withAlpha (0.65f * a), r.getX(), 0.f, cyan.withAlpha (a), r.getRight(), 0.f, false));
            g.fillPath (p);
            g.setColour (juce::Colours::white.withAlpha (0.55f * a)); g.strokePath (p, juce::PathStrokeType (1.f));
        };
        if (playX >= r.getX() && playX <= r.getRight())
        {
            g.saveState(); g.reduceClipRegion (juce::Rectangle<int> ((int) r.getX(), (int) r.getY(), (int) (playX - r.getX()) + 1, (int) r.getHeight())); fillWith (1.f); g.restoreState();
            g.saveState(); g.reduceClipRegion (juce::Rectangle<int> ((int) playX, (int) r.getY(), (int) (r.getRight() - playX) + 1, (int) r.getHeight())); fillWith (0.4f); g.restoreState();
        }
        else fillWith (1.f);
    };
    auto drawPlayhead = [&] (juce::Rectangle<float> r, float px, float cyv, float halfH)
    {
        juce::ColourGradient gl (cyan.withAlpha (0.f), px - 18.f, 0.f, cyan.withAlpha (0.f), px + 18.f, 0.f, false);
        gl.addColour (0.5, cyan.withAlpha (0.45f));
        g.setGradientFill (gl); g.fillRect (px - 18.f, r.getY() + 2.f, 36.f, r.getHeight() - 4.f);
        g.setColour (juce::Colours::white); g.fillRect (px - 0.75f, r.getY() + 2.f, 1.5f, r.getHeight() - 4.f);
        juce::Random rng ((int) (t * 14.0) + (int) r.getY());
        for (int k = 0; k < 8; ++k)
        {
            const float sx2 = px + (rng.nextFloat() - 0.5f) * 26.f, sy = cyv + (rng.nextFloat() - 0.5f) * halfH * 1.7f;
            const float sr2 = 0.8f + rng.nextFloat() * 1.8f;
            g.setColour (juce::Colours::white.withAlpha (0.35f + 0.5f * rng.nextFloat()));
            g.fillEllipse (sx2 - sr2, sy - sr2, sr2 * 2.f, sr2 * 2.f);
        }
    };

    const float f = proc.previewFraction();
    const bool playing = f >= 0.f;

    if (ui.out.len > 0 && ui.out.tlMax.size() > 1)
    {
        const int cols = (int) ui.out.tlMax.size();
        std::vector<float> hi (ui.out.tlMax), lo (ui.out.tlMin);
        const double total = (double) ui.out.len;
        float mxAbs = 1e-4f;
        for (int c = 0; c < cols; ++c)
        {
            const double s0 = total * c / cols, s1 = total * (c + 1) / cols;
            for (auto& lv : ui.out.layers)
            {
                const float env = lv.envTL[(size_t) c];
                if (env <= 0.f) continue;
                const float add = env * winGain (lv.start, lv.len, s0, s1);
                hi[(size_t) c] += add; lo[(size_t) c] -= add;
            }
            mxAbs = std::max ({ mxAbs, hi[(size_t) c], -lo[(size_t) c] });
        }
        const float px = ol.getX() + f * ol.getWidth();
        drawEnv (ol, hi, lo, mxAbs, playing ? px : -1.f);

        for (auto& lv : ui.out.layers)
        {   // each riser lands on its word
            const float rx = ol.getX() + (float) ((double) lv.start / total) * ol.getWidth(), tx = ol.getX() + (float) ((double) lv.selStart / total) * ol.getWidth();
            if (lv.selStart > lv.start + 1 && ui.out.pre + ui.takeLen >= lv.selStart)
            {
                g.setColour (cyan.withAlpha (0.10f)); g.fillRect (rx, ol.getY() + 2.f, tx - rx, ol.getHeight() - 4.f);
                g.setColour (cyan.withAlpha (0.9f)); g.fillRect (tx - 0.5f, ol.getY() + 2.f, 1.f, ol.getHeight() - 4.f);
                g.setFont (font (9.f, true));
                if (tx - rx > 44.f) g.drawText ("RISER", (int) rx + 6, (int) ol.getY() + 4, 60, 12, juce::Justification::topLeft);
                g.drawText ("TU PALABRA", (int) tx + 6, (int) ol.getY() + 4, 80, 12, juce::Justification::topLeft);
            }
        }
        if (playing) drawPlayhead (ol, px, ol.getCentreY(), ol.getHeight() * 0.5f - 6.f);
        else
        {   // start marker (click / space plays from here)
            const float cx = ol.getX() + proc.cursorFraction() * ol.getWidth();
            g.setColour (juce::Colours::white.withAlpha (0.85f)); g.fillRect (cx - 0.75f, ol.getY() + 2.f, 1.5f, ol.getHeight() - 4.f);
            juce::Path tri; tri.addTriangle (cx - 5.f, ol.getY() + 1.f, cx + 5.f, ol.getY() + 1.f, cx, ol.getY() + 9.f);
            g.fillPath (tri);
        }
        if (hoverX >= 0.f)
        {
            g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (hoverX - 0.5f, ol.getY() + 2.f, 1.f, ol.getHeight() - 4.f);
            const double secs = (double) ui.out.len / sr * juce::jlimit (0.0, 1.0, (double) ((hoverX - ol.getX()) / ol.getWidth()));
            g.setColour (juce::Colours::white); g.setFont (font (9.5f, true));
            g.drawText (juce::String (secs, 2) + " s", (int) hoverX + 5, (int) ol.getBottom() - 16, 60, 12, juce::Justification::centredLeft);
        }
        g.setColour (dim); g.setFont (font (9.5f, true));
        g.drawText (juce::String ((double) ui.out.len / sr, 2) + " s", ol.toNearestInt().reduced (8, 4), juce::Justification::topRight);

        // ---- riser-only lane: one block per kept word
        const int nl = (int) ui.out.layers.size();
        const float gap = 8.f, sw = (rl.getWidth() - gap * (float) (nl - 1)) / (float) nl;
        const size_t pos = proc.previewSample();
        float mxAll = 1e-4f;
        for (auto& lv : ui.out.layers) for (auto v : lv.envOwn) mxAll = std::max (mxAll, v);
        for (int j = 0; j < nl; ++j)
        {
            const auto& lv = ui.out.layers[(size_t) j];
            const juce::Rectangle<float> sl (rl.getX() + (sw + gap) * (float) j, rl.getY(), sw, rl.getHeight());
            const int nc = (int) lv.envOwn.size();
            std::vector<float> h2 ((size_t) nc), l2 ((size_t) nc);
            for (int c = 0; c < nc; ++c)
            {
                const double s0 = (double) lv.len * c / nc, s1 = (double) lv.len * (c + 1) / nc;
                const float v = lv.envOwn[(size_t) c] * winGain (0, lv.len, s0, s1);
                h2[(size_t) c] = v; l2[(size_t) c] = -v;
            }
            const bool inside = playing && pos >= lv.start && pos < lv.start + lv.len;
            const float pxr = inside ? sl.getX() + (float) ((double) (pos - lv.start) / (double) lv.len) * sl.getWidth() : -1.f;
            drawEnv (sl, h2, l2, mxAll, pxr);
            if (inside) drawPlayhead (sl, pxr, sl.getCentreY(), sl.getHeight() * 0.5f - 6.f);
            if (nl > 1) { g.setColour (cyan); g.setFont (font (10.f, true)); g.drawText (juce::String (j + 1), (int) sl.getX() + 6, (int) sl.getY() + 3, 20, 12, juce::Justification::topLeft); }
            g.setColour (dim); g.setFont (font (9.5f, true));
            g.drawText (juce::String ((double) lv.len / sr, 2) + " s", sl.toNearestInt().reduced (8, 4), juce::Justification::topRight);
        }
    }
    else
    {
        for (auto r : { ol, rl })
        {
            g.setColour (stroke); g.drawLine (r.getX() + 10.f, r.getCentreY(), r.getRight() - 10.f, r.getCentreY(), 1.2f);
            g.setColour (dim); g.setFont (font (10.5f, true));
            g.drawText (ui.hasTake ? "GENERANDO..." : U8 ("AQUÍ APARECERÁ EL RISER"), r.toNearestInt(), juce::Justification::centred);
        }
    }
    if (proc.isRendering() && ui.hasTake)
    {
        g.setColour (cyan); g.setFont (font (9.5f, true));
        g.drawText ("GENERANDO...", ol.toNearestInt().reduced (8, 4), juce::Justification::topLeft);
    }
}

// ================================================================================================
// HelpDot: little "?" on a card, click for a full explanation
// ================================================================================================
HelpDot::HelpDot (const juce::String& t, const juce::String& b) : title (t), body (b)
{
    setHelp (*this, U8 ("AYUDA: haz clic en el ? para leer para qué sirve este bloque."));
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void HelpDot::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (hover ? cyan.withAlpha (0.35f) : accent.withAlpha (0.25f)); g.fillEllipse (r);
    g.setColour (hover ? cyan : accent.brighter (0.3f)); g.drawEllipse (r, 1.4f);
    g.setColour (juce::Colours::white); g.setFont (font (12.f, true));
    g.drawText ("?", getLocalBounds(), juce::Justification::centred);
}

void HelpDot::mouseDown (const juce::MouseEvent&)
{
    if (onOpen) onOpen (this, title, body);
}

namespace
{
// small readable bubble that pops out of the "?" it was opened from
struct HelpBubble : public juce::Component
{
    HelpBubble (const juce::String& t, const juce::String& body) : title (t)
    {
        as.setJustification (juce::Justification::topLeft);
        as.setLineSpacing (4.f);
        as.append (body, font (15.f), text);
        layout.createLayout (as, 376.f);
        setSize (416, 52 + (int) std::ceil (layout.getHeight()) + 22);
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff0a0f3a)); g.fillRoundedRectangle (r, 10.f);
        g.setColour (brand); g.fillRoundedRectangle (r.withHeight (40.f), 10.f); g.fillRect (0.f, 24.f, r.getWidth(), 16.f);
        g.setColour (juce::Colours::white); g.setFont (font (17.f, true));
        g.drawText (title, 18, 0, getWidth() - 36, 40, juce::Justification::centredLeft);
        layout.draw (g, juce::Rectangle<float> (20.f, 52.f, 376.f, layout.getHeight() + 4.f));
    }
    juce::String title;
    juce::AttributedString as;
    juce::TextLayout layout;
};
}

void IrkRiserAudioProcessorEditor::showBubble (HelpDot* from, const juce::String& t, const juce::String& b)
{
    juce::Component* anchor = from != nullptr ? (juce::Component*) from : (juce::Component*) &helpBtn;
    juce::CallOutBox::launchAsynchronously (std::make_unique<HelpBubble> (t, b), anchor->getBounds(), &content);
}

// ================================================================================================
// ShapeView  (pump / wave curve)
// ================================================================================================
static const juce::String kWaveNames[] = { "ONDA", U8 ("TRIÁNGULO"), "CUADRADA", "PULSO", "SIDECHAIN" };

float ShapeView::getParam (const juce::String& id) const { return proc.apvts.getRawParameterValue (id)->load(); }

void ShapeView::setParam (const juce::String& id, float plain)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
        p->endChangeGesture();
    }
}

void PanView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const auto pump = proc.livePump();
    const bool on = pump.panPat > 0;
    g.setColour (juce::Colour (0xff070b30)); g.fillRoundedRectangle (r, 9.f);
    g.setColour (on ? cyan.withAlpha (0.7f) : stroke); g.drawRoundedRectangle (r, 9.f, 1.3f);
    const auto in = r.reduced (34.f, 8.f);
    g.setColour (stroke); g.drawHorizontalLine ((int) in.getCentreY(), in.getX(), in.getRight());
    g.setFont (font (11.f, true)); g.setColour (juce::Colours::white);
    g.drawText ("IZQ", (int) r.getX() + 4, (int) in.getY(), 30, (int) in.getHeight(), juce::Justification::centredLeft);
    g.drawText ("DER", (int) r.getRight() - 34, (int) in.getY(), 30, (int) in.getHeight(), juce::Justification::centredRight);
    if (! on)
    {
        g.setColour (dim); g.drawText ("SIN PANEO  (el riser queda al centro)", in.toNearestInt(), juce::Justification::centred);
        return;
    }
    juce::Path p;
    const int N = 160;
    for (int i = 0; i <= N; ++i)
    {
        const float u = (float) i / (float) N;
        const float pos = irk::panPos (pump, (double) u * 1000.0, 1000.0);
        const float x = in.getX() + u * in.getWidth(), y = in.getCentreY() - pos * in.getHeight() * 0.5f;     // left = up
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (cyan.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (5.f));
    g.setColour (cyan); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ShapeView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getParam (ids::tremOn) > 0.5f;
    const int wv = juce::jlimit (0, 4, (int) getParam (ids::tremWave));
    const float shape = getParam (ids::tremShape), depth = getParam (ids::tremDepth);
    g.setColour (juce::Colour (0xff070b30)); g.fillRoundedRectangle (r, 9.f);
    g.setColour (on ? cyan.withAlpha (0.7f) : stroke); g.drawRoundedRectangle (r, 9.f, 1.3f);

    const auto in = r.reduced (10.f, 14.f);
    juce::Path p;
    const int N = 200;
    for (int i = 0; i <= N; ++i)
    {
        const double x = 2.0 * (double) i / (double) N;                         // two cycles
        const float s = irk::detail::tremShaped (wv, x - std::floor (x), shape);
        const float gain = 1.f - depth * 0.5f * (1.f - s);
        const float px = in.getX() + in.getWidth() * (float) i / (float) N, py = in.getBottom() - gain * in.getHeight();
        if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
    }
    juce::Path fill (p);
    fill.lineTo (in.getRight(), in.getBottom()); fill.lineTo (in.getX(), in.getBottom()); fill.closeSubPath();
    const float a = on ? 1.f : 0.35f;
    g.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.5f * a), 0.f, in.getY(), brand.withAlpha (0.15f * a), 0.f, in.getBottom(), false));
    g.fillPath (fill);
    g.setColour (accent.withAlpha (0.3f * a)); g.strokePath (p, juce::PathStrokeType (5.f));
    g.setColour (juce::Colours::white.withAlpha (on ? 0.95f : 0.45f)); g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved));

    g.setFont (font (9.5f, true));
    g.setColour (on ? cyan : dim);
    g.drawText (kWaveNames[wv], (int) r.getX() + 8, (int) r.getY() + 3, 120, 12, juce::Justification::centredLeft);
    if (! on)
    {
        g.setColour (juce::Colours::white.withAlpha (0.85f)); g.setFont (font (10.5f, true));
        g.drawText ("APAGADO - TOCA PARA ACTIVAR", getLocalBounds(), juce::Justification::centred);
    }
}

void ShapeView::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        const int cur = juce::jlimit (0, 4, (int) getParam (ids::tremWave));
        for (int i = 0; i < 5; ++i) m.addItem (i + 1, kWaveNames[i], true, i == cur);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int res)
        {
            if (res <= 0) return;
            if (onTouch) onTouch();
            setParam (ids::tremWave, (float) (res - 1));
        });
        return;
    }
    if (onTouch) onTouch();
    startShape = getParam (ids::tremShape); startDepth = getParam (ids::tremDepth);
}

void ShapeView::mouseDrag (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu()) return;
    setParam (ids::tremShape, juce::jlimit (0.f, 1.f, startShape + (float) e.getDistanceFromDragStartX() / 160.f));
    setParam (ids::tremDepth, juce::jlimit (0.f, 1.f, startDepth - (float) e.getDistanceFromDragStartY() / 70.f));
}

void ShapeView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onTouch) onTouch();
    setParam (ids::tremWave, (float) (((int) getParam (ids::tremWave) + 1) % 5));
}

// ================================================================================================
// DragButton
// ================================================================================================
void DragButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (4.f);
    const bool ok = proc.hasOutput();
    const double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float pulse = 0.5f + 0.5f * (float) std::sin (t * 3.0);
    const auto c = ok ? (hover ? cyan : accent) : stroke;
    if (ok)
    {   // pulsing aura
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (cyan.withAlpha ((0.10f + 0.16f * pulse + (hover ? 0.12f : 0.f)) / (float) i));
            g.fillRoundedRectangle (r.expanded ((float) i * 1.0f), 12.f);
        }
        g.setGradientFill (juce::ColourGradient (brand.brighter (0.15f), r.getX(), 0.f, juce::Colour (0xff0a1260), r.getRight(), 0.f, false));
    }
    else g.setColour (juce::Colour (0xff070b30));
    g.fillRoundedRectangle (r, 10.f);

    if (ok)
    {
        juce::Path clip; clip.addRoundedRectangle (r, 10.f);
        g.saveState();
        g.reduceClipRegion (juce::Rectangle<int> ((int) r.getX(), (int) r.getY(), (int) r.getWidth(), (int) r.getHeight()));
        g.addTransform (juce::AffineTransform());
        // shine sweeping across
        const float sx = r.getX() - 60.f + (float) std::fmod (t * 0.45, 1.0) * (r.getWidth() + 120.f);
        juce::ColourGradient sh (cyan.withAlpha (0.f), sx - 60.f, 0.f, cyan.withAlpha (0.f), sx + 60.f, 0.f, false);
        sh.addColour (0.5, juce::Colours::white.withAlpha (0.28f));
        g.setGradientFill (sh); g.fillRect (r);
        // sparks rising
        for (int k = 0; k < 18; ++k)
        {
            const float ph = (float) std::fmod (t * (0.25 + 0.05 * (k % 4)) + k * 0.137, 1.0);
            const float x = r.getX() + (float) std::fmod (k * 53.7 + 11.0, (double) r.getWidth());
            const float y = r.getBottom() - ph * r.getHeight();
            const float a = std::sin (ph * juce::MathConstants<float>::pi) * 0.85f;
            const float sz = 1.5f + (float) (k % 3);
            g.setColour (juce::Colours::white.withAlpha (a));
            g.fillEllipse (x - sz * 0.5f, y - sz * 0.5f, sz, sz);
        }
        g.restoreState();
    }
    g.setColour (c.withAlpha (ok ? 0.75f + 0.25f * pulse : 0.5f)); g.drawRoundedRectangle (r, 10.f, ok ? 2.2f : 1.6f);

    // grip dots
    g.setColour (ok ? juce::Colours::white.withAlpha (0.9f) : dim);
    for (int cx = 0; cx < 2; ++cx) for (int cy = 0; cy < 3; ++cy)
        g.fillEllipse (r.getX() + 14.f + (float) cx * 8.f, r.getCentreY() - 10.f + (float) cy * 8.f, 4.f, 4.f);

    const juce::Rectangle<int> tr ((int) r.getX() + 40, (int) r.getY() + 2, 232, (int) r.getHeight() - 4);
    g.setFont (font (18.f, true));
    if (ok)
        for (int i = 2; i >= 1; --i)
        {
            g.setColour (cyan.withAlpha ((0.15f + 0.25f * pulse) / (float) i));
            g.drawText ("ARRASTRAR AL DAW", tr.expanded (i), juce::Justification::centredLeft);
        }
    g.setColour (ok ? juce::Colours::white : dim);
    g.drawText ("ARRASTRAR AL DAW", tr, juce::Justification::centredLeft);
    g.setColour (ok ? juce::Colour (0xffbff0ff) : dim); g.setFont (font (10.5f, true));
    juce::String sub = ok ? U8 ("suéltalo en tu lista de reproducción (solo el riser)  -  doble clic = guardar WAV")
                          : "primero graba o suelta una toma para generar el riser";
    if (ok && proc.getDropBar() > 0)
    {
        const float bt = proc.getDropBeat();
        sub = U8 ("SUÉLTALO EN EL COMPÁS ") + juce::String (proc.getDropBar()) + (bt > 1.02f ? U8 (", TIEMPO ") + juce::String (bt, 1) : juce::String())
              + U8 ("  -  cae justo en tu palabra");
        g.setColour (juce::Colour (0xff9dffd8)); g.setFont (font (12.5f, true));
    }
    g.drawText (sub, (int) r.getX() + 262, (int) r.getY() + 2, (int) r.getWidth() - 272, (int) r.getHeight() - 4, juce::Justification::centredRight);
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
    chooser = std::make_unique<juce::FileChooser> ("Guardar riser como WAV",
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
    g.drawText (U8 ("CÓMO FUNCIONA"), 24, 14, 300, 24, juce::Justification::centredLeft);
    g.setColour (dim); g.setFont (font (10.f, true));
    g.drawText ("haz clic en cualquier parte para cerrar", getWidth() - 284, 16, 260, 16, juce::Justification::centredRight);

    const juce::String steps[] = {
        "1   GRABAR  ->  dale play a tu voz en el DAW  ->  PARAR.  (o arrastra un audio encima del plugin)",
        "2   Haz clic en una caja azul (palabra) o arrastra sobre la onda para elegir tu trozo. Mueve los bordes para recortar.",
        U8 ("3   El riser se arma solo y suena junto a tu toma completa. Clic en RESULTADO = escuchar desde ahí. ESPACIO = play / pausa."),
        "4   Cambia de preset con < > o la rueda del mouse. El dado crea uno al azar.",
        U8 ("5   ARRASTRAR AL DAW  ->  suéltalo en la lista de reproducción, justo antes de tu palabra (doble clic = guardar WAV).") };
    g.setFont (font (11.5f, true));
    int y = 48;
    for (auto& s : steps) { g.setColour (text); g.drawText (s, 24, y, getWidth() - 48, 18, juce::Justification::centredLeft); y += 22; }

    struct Item { juce::String k; juce::String v; };
    const Item left[] = {
        { "PUMP / ONDA", "El efecto de bombeo. Arrastra el dibujo: izquierda/derecha = forma (suave a cuadrada), arriba/abajo = fuerza. Clic derecho = elegir forma. Se activa solo al tocarlo." },
        { "VELOCIDAD", U8 ("Qué tan rápido pulsa el bombeo (1/4 lento ... 1/64 muy rápido), sincronizado al BPM.") },
        { "ACELERAR", U8 ("Los pulsos van más y más rápido hasta el final del riser.") },
        { "LARGO", U8 ("Duración del riser en compases (¼ = 1 tiempo). Más corto = más fácil de encajar.") },
        { U8 ("TAMAÑO / TONO"), U8 ("Tamaño de la reverb (cola) y color (oscuro a brillante). El motor del riser.") },
        { "SUBIDA", "Forma del crecimiento: baja = parejo, alta = casi silencio y explota al final." },
        { "SUBE TONO", U8 ("Cuántos semitonos sube el riser (+12 = una octava).") },
        { "CURVA TONO", U8 ("Solo actúa si SUBE TONO > 0: cuándo sube (izquierda = desde el inicio, derecha = al final).") } };
    const Item right[] = {
        { "BARRIDO", "Un filtro que se abre: empieza oscuro y termina brillante." },
        { "ADELGAZA", "Va quitando graves: el riser se vuelve fino y tenso antes del drop." },
        { "RUIDO", U8 ("Agrega una capa de ruido que sube (el clásico 'shhhh').") },
        { "DRIVE / ANCHO", U8 ("Saturación y ancho estéreo (200% = muy ancho).") },
        { "CORTE GRAVES", "Corta graves del resultado para que no ensucie tu mezcla." },
        { "CIERRE", U8 ("0 = corte seco en lo más fuerte (ideal antes del drop). Más = termina suave.") },
        { "CON TU TOMA", "Activado: escuchas tu toma completa con el riser cayendo justo en tu palabra. Apagado: solo el riser." },
        { "ESCUCHAR / DAW", "REPETIR = loop. DAW = toma el BPM del DAW; arrastra la caja BPM para ponerlo a mano." } };
    const int colW = (getWidth() - 72) / 2;
    int yL = 176, yR = 176;
    for (auto& it : left)
    {
        g.setColour (cyan); g.setFont (font (10.5f, true)); g.drawText (it.k, 24, yL, 100, 34, juce::Justification::topLeft);
        g.setColour (text); g.setFont (font (10.5f)); g.drawFittedText (it.v, 126, yL, colW - 104, 40, juce::Justification::topLeft, 3);
        yL += 50;
    }
    for (auto& it : right)
    {
        const int x = 24 + colW + 24;
        g.setColour (cyan); g.setFont (font (10.5f, true)); g.drawText (it.k, x, yR, 100, 34, juce::Justification::topLeft);
        g.setColour (text); g.setFont (font (10.5f)); g.drawFittedText (it.v, x + 102, yR, colW - 104, 40, juce::Justification::topLeft, 3);
        yR += 50;
    }
}

// ================================================================================================
// Editor
// ================================================================================================
static juce::String pctText (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; }
static juce::String kDefaultHelp = U8 ("Pasa el mouse sobre cualquier perilla o botón para ver qué hace.   ESPACIO = play / pausa.   ? = guía completa.");

IrkRiserAudioProcessorEditor::IrkRiserAudioProcessorEditor (IrkRiserAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), wave (p), live (p), bpmBox (p), presetSel (p), heartBtn (p), favBar (p),
      modeSel (p.apvts, ids::mode, { "RISER", "STUTTERS" }),
      monitorSel (p.apvts, ids::monitor, SA ({ "SOLO PLUGIN", "CON TU MEZCLA", U8 ("ANTES / DESPUÉS") })),
      listenSeg (p.apvts, ids::listen, SA ({ "SOLO RISER", "RISER + PALABRA", "TODA LA TOMA" })),
      typeSel (p.apvts, ids::type), dragBtn (p), shapeView (p), panSel (p.apvts, ids::panPat), chopScaleSel (p.apvts, ids::chopScale), panView (p),
      lengthSeg (p.apvts, ids::length, { "1/4", "1/2", "3/4", "1", "1.5", "2", "3", "4", "6", "8" }),
      waveSel (p.apvts, ids::tremWave, SA ({ "ONDA", U8 ("TRIÁN."), "CUADR.", "PULSO", "SIDEC." })),
      rateSeg (p.apvts, ids::tremRate, { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64" })
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content);
    helpText = kDefaultHelp;

    auto& A = proc.apvts;
    auto fmtPct = [] (double v) { return pctText (v); };
    kPitch = std::make_unique<Knob> (A, ids::pitch, "SUBE TONO", [] (double v) { return "+" + juce::String (v, 1) + " st"; },
        U8 ("SUBE TONO: cuántos semitonos sube el riser hacia el final (0 = no sube, +12 = una octava)."));
    kCurve = std::make_unique<Knob> (A, ids::curve, "CURVA TONO", fmtPct,
        U8 ("CURVA TONO: solo actúa si SUBE TONO es mayor que 0. Izquierda = sube desde el inicio, derecha = sube de golpe al final."));
    kSweep = std::make_unique<Knob> (A, ids::sweep, "BARRIDO", fmtPct,
        "BARRIDO: un filtro que se abre durante el riser: empieza oscuro/apagado y termina brillante.");
    kHp = std::make_unique<Knob> (A, ids::hpRise, "ADELGAZA", fmtPct,
        "ADELGAZA: va quitando graves mientras sube, el riser se vuelve fino y tenso justo antes del drop.");
    kNoise = std::make_unique<Knob> (A, ids::noise, "RUIDO", fmtPct,
        U8 ("RUIDO: agrega una capa de ruido que sube bajo la voz (el clásico 'shhhh')."));
    kBuild = std::make_unique<Knob> (A, ids::build, "SUBIDA", fmtPct,
        "SUBIDA: forma del crecimiento. Baja = crece parejo, alta = casi silencio al inicio y explota al final.");
    kDrive = std::make_unique<Knob> (A, ids::drive, "DRIVE", fmtPct,
        U8 ("DRIVE: saturación. Hace el riser más grueso, agresivo y presente."));
    kDriveS = std::make_unique<Knob> (A, ids::drive, "DRIVE", fmtPct,
        U8 ("DRIVE: saturación. Hace los stutters más gruesos, agresivos y presentes."));
    kSize = std::make_unique<Knob> (A, ids::size, U8 ("TAMAÑO"), fmtPct,
        U8 ("TAMAÑO: tamaño de la reverb. Más grande = cola más larga y ancha. Es el motor del riser."));
    kTone = std::make_unique<Knob> (A, ids::tone, "TONO", [] (double v) { return v < 0.34 ? juce::String ("Oscuro ") + juce::String (juce::roundToInt (v * 100)) : v > 0.66 ? juce::String ("Brillante ") + juce::String (juce::roundToInt (v * 100)) : juce::String (U8 ("Cálido ")) + juce::String (juce::roundToInt (v * 100)); },
        "TONO: color de la reverb. Izquierda = oscuro y suave, derecha = brillante y aireado.");
    kWidth = std::make_unique<Knob> (A, ids::width, "ANCHO", [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; },
        U8 ("ANCHO: ancho estéreo de la reverb. 100% = normal, 200% = muy ancho."));
    kSeqDens = std::make_unique<Knob> (A, ids::seqDens, "DENSIDAD", fmtPct,
        U8 ("DENSIDAD: cuántos golpes o pasos se tocan del patrón. Bajo = pocos y espaciados, alto = lleno de cortes."));
    kSeqSlices = std::make_unique<Knob> (A, ids::seqSlices, "TROZOS", [] (double v) { return juce::String (juce::roundToInt (v)); },
        U8 ("TROZOS: en cuántos pedacitos se corta tu selección para armar el patrón."));
    kSeqGate = std::make_unique<Knob> (A, ids::seqGate, "PUERTA", fmtPct,
        U8 ("PUERTA: largo de cada corte. Bajo = cortes secos tipo staccato, alto = notas largas y pegadas."));
    kSeqSwing = std::make_unique<Knob> (A, ids::seqSwing, "SWING", fmtPct,
        U8 ("SWING: atrasa los pasos pares para darle un groove más suelto y humano."));
    kSeqAccel = std::make_unique<Knob> (A, ids::seqAccel, "ACELERA", fmtPct,
        U8 ("ACELERA: qué tan rápido se aceleran las repeticiones, los rolls o el freno de cinta. Alto = acelera casi al final de golpe."));
    kPanSt = std::make_unique<Knob> (A, ids::outPan, "PANEO", [] (double v)
        {
            if (std::abs (v) < 0.02) return juce::String ("CENTRO");
            return (v < 0 ? juce::String ("IZQ ") : juce::String ("DER ")) + juce::String (juce::roundToInt (std::abs (v) * 100));
        },
        U8 ("PANEO: dónde suena el riser en el estéreo. Izquierda, centro o derecha (doble clic = centro). Se mantiene al cambiar de preset. Para que el riser VIAJE de un lado a otro usa la pestaña MOVIMIENTO."));
    kChopN = std::make_unique<Knob> (A, ids::chopN, "REPETICIONES", [] (double v) { return juce::String (juce::roundToInt (v)) + "x"; },
        U8 ("REPETICIONES: cuántas veces se repite el pedacito de voz hasta llegar a tu palabra. Pocas = escalones grandes y claros, muchas = efecto metralleta."));
    kChopSemis = std::make_unique<Knob> (A, ids::chopSemis, "RECORRIDO", [] (double v) { return (v > 0 ? "+" : "") + juce::String (v, 1) + " st"; },
        U8 ("RECORRIDO: cuántos semitonos sube el pitch de la primera a la última repetición (+12 = una octava). En NEGATIVO baja: el efecto al revés."));
    kChopGlide = std::make_unique<Knob> (A, ids::chopGlide, "DESLIZA", fmtPct,
        U8 ("DESLIZA: 0% = cada repetición suena en una sola nota (escalera). 100% = cada repetición se desliza hasta la nota siguiente (sirena / dientes de sierra)."));
    kChopShrink = std::make_unique<Knob> (A, ids::chopShrink, "ACORTA", fmtPct,
        U8 ("ACORTA: qué tanto se acortan las repeticiones. 0% = todas del mismo largo, 100% = la última es 16 veces más corta (se acelera mucho)."));
    kChopJit = std::make_unique<Knob> (A, ids::chopJitter, "RITMO LIBRE", fmtPct,
        U8 ("RITMO LIBRE: desordena los tiempos entre repeticiones, unas llegan antes y otras después. 0% = reloj perfecto, 100% = muy humano e impredecible."));
    kChopChaos = std::make_unique<Knob> (A, ids::chopChaos, "SALTOS", fmtPct,
        U8 ("SALTOS: el pitch se desvía al azar de la escalera y a veces pega saltos de octava. Alto = melodías locas pero que siguen subiendo."));
    kChopRat = std::make_unique<Knob> (A, ids::chopRatchet, "REBOTES", fmtPct,
        U8 ("REBOTES: probabilidad de que una repetición se parta en una ráfaga rápida de 2 o 3 golpes (da-da-da)."));
    kChopRest = std::make_unique<Knob> (A, ids::chopRests, "SILENCIOS", fmtPct,
        U8 ("SILENCIOS: algunas repeticiones se saltan y dejan respirar el efecto. La primera y las últimas siempre suenan."));
    kChopSlice = std::make_unique<Knob> (A, ids::chopSliceVar, "TROZOS", fmtPct,
        U8 ("TROZOS: cada repetición toma una parte distinta de tu palabra y algunas suenan al revés. 0% = siempre el mismo pedacito."));
    kChopZig = std::make_unique<Knob> (A, ids::chopZig, "ZIGZAG", fmtPct,
        U8 ("ZIGZAG: el pitch va arriba y abajo en cada repetición mientras sigue subiendo en total."));
    kSeqSeed = std::make_unique<Knob> (A, ids::seqSeed, "SEMILLA", [] (double v) { return "#" + juce::String (juce::roundToInt (v)); },
        U8 ("SEMILLA: cambia el patrón al azar sin tocar nada más. Muévela hasta que te guste el ritmo."));
    kTremDepth = std::make_unique<Knob> (A, ids::tremDepth, "FUERZA", fmtPct,
        U8 ("PUMP FUERZA: qué tan profundo baja el volumen en cada pulso. 100% = corte total."));
    kTremShape = std::make_unique<Knob> (A, ids::tremShape, "FORMA", fmtPct,
        U8 ("PUMP FORMA: 0% = ondas suaves y redondas, 100% = bordes duros tipo cuadrada. Cambia la sensación del bombeo al instante."));
    kTremAccel = std::make_unique<Knob> (A, ids::tremAccel, "ACELERAR", [] (double v)
        {
            if (std::abs (v) < 0.02) return juce::String ("NO");
            return juce::String (v > 0 ? "ACEL x" : "FRENA x") + juce::String (juce::roundToInt (std::pow (2.0, std::abs (v) * 4.0)));
        },
        U8 ("ACELERAR: derecha = el pump empieza LENTO y se va haciendo RÁPIDO (x2 ... x16). Izquierda = empieza rápido y FRENA. Al centro no cambia. Mira el dibujo de la forma: se mueve en vivo."));
    kTremWhen = std::make_unique<Knob> (A, ids::tremWhen, U8 ("CUÁNDO"), [] (double v)
        {
            return v < 0.25 ? juce::String ("AL INICIO") : v > 0.75 ? juce::String ("AL FINAL") : juce::String ("EN MEDIO");
        },
        U8 ("CUÁNDO: en qué parte del riser ocurre el cambio de velocidad. Izquierda = enseguida, al principio. Derecha = se queda lento y acelera (o frena) al final."));
    kFadeIn = std::make_unique<Knob> (A, ids::lvFadeIn, "FADE IN", fmtPct,
        U8 ("FADE IN: el riser entra subiendo el volumen poco a poco. 0% = entra normal, 100% = sube durante todo el riser."));
    kFadeOut = std::make_unique<Knob> (A, ids::lvFadeOut, "FADE OUT", fmtPct,
        U8 ("FADE OUT: el volumen baja al final. 0% = corte normal, más alto = se apaga durante más tiempo."));
    kPanW = std::make_unique<Knob> (A, ids::panWidth, "ANCHO", fmtPct,
        U8 ("ANCHO DEL PANEO: qué tan lejos llega hacia los lados. 50-70% se siente natural, 100% va de lado a lado."));
    kPanS = std::make_unique<Knob> (A, ids::panSpeed, "VELOCIDAD", [] (double v) { return juce::String (v, 1) + " idas"; },
        U8 ("VELOCIDAD DEL PANEO: cuántas idas y vueltas hace durante el riser (solo en los vaivenes y el zigzag)."));
    kPhaserMix = std::make_unique<Knob> (A, ids::phaserMix, "MIX", fmtPct, "PHASER MIX: cantidad de phaser.");
    kChorusMix = std::make_unique<Knob> (A, ids::chorusMix, "MIX", fmtPct, "CHORUS MIX: cantidad de chorus.");
    kEchoMix = std::make_unique<Knob> (A, ids::echoMix, "MIX", fmtPct, "ECHO MIX: cantidad de eco ping-pong (1/8 con puntillo, sincronizado al BPM).");
    kLowCut = std::make_unique<Knob> (A, ids::lowCut, "CORTE GRAVES", [] (double v) { return juce::String (juce::roundToInt (v)) + " Hz"; },
        "CORTE GRAVES: quita graves del resultado final para que el riser no ensucie tu mezcla.");
    kLevel = std::make_unique<Knob> (A, ids::level, "VOLUMEN", [] (double v) { return juce::String (v, 1) + " dB"; },
        U8 ("VOLUMEN: volumen de salida. El riser siempre se normaliza antes, así que es fácil de ajustar."));
    kEndFade = std::make_unique<Knob> (A, ids::endFade, "CIERRE", fmtPct,
        U8 ("CIERRE: 0% = corte seco en lo más fuerte (ideal justo antes de un drop). Súbelo para que termine suave."));
    kRepeats = std::make_unique<Knob> (A, ids::repeats, "VECES", [] (double v) { return juce::String (juce::roundToInt (v)); },
        U8 ("VECES: cuántas veces se repite el trozo de voz."));
    kFade = std::make_unique<Knob> (A, ids::fadeIn, "ENTRADA", fmtPct,
        "ENTRADA: las repeticiones van subiendo de volumen. 0% = todas iguales.");
    kPan = std::make_unique<Knob> (A, ids::pan, "PAN", fmtPct,
        U8 ("PAN: cuánto rebotan las repeticiones entre izquierda y derecha."));
    kRevLevel = std::make_unique<Knob> (A, ids::revLevel, "REVERB", fmtPct,
        U8 ("REVERB: cantidad de cola de reverb después de los stutters."));

    kLength = std::make_unique<Knob> (A, ids::length, "LARGO", [] (double v)
        {
            static const char* n[] = { "1 tiempo", "2 tiempos", "3 tiempos", "1 compas", "1.5 comp", "2 comp", "3 comp", "4 comp", "6 comp", "8 comp" };
            return juce::String (n[juce::jlimit (0, 9, juce::roundToInt (v))]);
        },
        U8 ("LARGO: cuánto dura el riser. Gíralo hacia la izquierda para acortarlo (es el mismo control que los botones LARGO de abajo)."));

    for (auto* k : { kTremDepth.get(), kTremShape.get() }) k->setTicks (5);

    const juce::String pumpTxt = U8 ("El PUMP hace que el riser 'respire': el volumen sube y baja al ritmo de tu BPM.\n\n- Dibujo: arrastra izquierda/derecha para cambiar la forma (suave a cuadrada) y arriba/abajo para la fuerza. Clic derecho = elegir forma (Onda, Triángulo, Cuadrada, Pulso, Sidechain).\n- VELOCIDAD: qué tan seguido pulsa (1/4 lento y pesado ... 1/64 muy rápido).\n- ACELERAR: derecha = empieza lento y se vuelve rápido; izquierda = empieza rápido y frena. CUÁNDO elige en qué parte pasa el cambio. Puedes moverlos mientras escuchas.\n\nSe enciende solo al tocar cualquier control.");
    const juce::String soundTxt = U8 ("Aquí se arma el riser desde tu palabra. Mientras mueves estas perillas mira la barra 'SOLO EL RISER': ahí cambia la onda.\n\n- TAMAÑO: tamaño de la reverb, o sea qué tan larga y envolvente es la cola.\n- TONO: color, de oscuro a brillante.\n- SUBIDA: cómo crece. Baja = parejo, alta = casi silencio y explota al final.\n- LARGO: cuánto dura el riser, en compases (1 = un compás). Más corto es más fácil de encajar antes de tu palabra.");
    const juce::String riserTxt = U8 ("Detalles extra del riser (la onda de 'SOLO EL RISER' lo muestra):\n\n- SUBE TONO: cuánto sube de tono hasta el final. CURVA TONO solo actúa si SUBE TONO es mayor que 0.\n- BARRIDO: filtro que se abre. ADELGAZA: va quitando graves.\n- RUIDO: capa de ruido que sube. DRIVE: saturación. ANCHO: ancho estéreo.");
    const juce::String fxTxt = U8 ("Efectos clásicos sobre el riser: PHASER (movimiento), CHORUS (grosor y ancho) y ECHO (eco ping-pong sincronizado al BPM). Enciende el que quieras y ajusta MIX.");
    const juce::String outTxt = "CORTE GRAVES limpia los graves del resultado, VOLUMEN sube o baja la salida y CIERRE decide si el riser termina en seco (0%) o con un fundido suave.";
    const juce::String seqTxt = U8 ("El secuenciador corta tu selección en pedacitos y los acomoda como un beat, un roll o una repetición que se acelera. Sirve con tu voz y también con un beat que grabaste.\n\n- DENSIDAD: cuántos golpes se tocan.\n- TROZOS: en cuántos pedazos se corta la selección.\n- PUERTA: largo de cada corte.\n- SWING: groove más suelto.\n- ACELERA: qué tan rápido se aceleran los rolls y repeticiones, o cómo frena la cinta.\n- SEMILLA: cambia el patrón al azar; muévela hasta que te guste.\n\nElige el tipo (hype, sirena, chops, beat...) arriba a la derecha de la onda del riser.");
    const juce::String mvTxt = U8 ("Dos automatizaciones fáciles del riser, que suenan en vivo:\n\n- FADE IN / FADE OUT: el volumen sube al empezar y/o baja al terminar.\n- PANEO: cómo viaja el riser entre izquierda y derecha. Elige el recorrido con las flechas (Izq > Der, Der > Izq, vaivén, vaivén acelerado o frenado, zigzag al azar). ANCHO = hasta dónde llega (70% se siente natural) y VELOCIDAD = cuántas idas y vueltas.\n\nEl dibujo muestra el recorrido. Al arrastrar al DAW todo esto va incluido en el audio.");
    const std::pair<juce::String, juce::String> dd[] = { { "PUMP / ONDA", pumpTxt }, { "SONIDO DEL RISER", soundTxt }, { "RISER", riserTxt }, { "EFECTOS", fxTxt }, { "SALIDA", outTxt }, { "SECUENCIADOR", seqTxt }, { "FADE Y PANEO", mvTxt } };
    for (auto& d : dd) { dots.push_back (std::make_unique<HelpDot> (d.first, d.second)); content.addAndMakeVisible (*dots.back()); }

    // touching any pump control switches the pump on by itself (no hunting for the ON button)
    for (auto* k : { kTremDepth.get(), kTremShape.get(), kTremAccel.get(), kTremWhen.get() }) k->onTouch = [this] { enablePump(); };
    waveSel.onTouch = rateSeg.onTouch = shapeView.onTouch = [this] { enablePump(); };

    for (auto* k : { kPanSt.get(), kChopJit.get(), kChopChaos.get(), kChopRat.get(), kChopRest.get(), kChopSlice.get(), kChopZig.get(), kChopN.get(), kChopSemis.get(), kChopGlide.get(), kChopShrink.get(), kSeqDens.get(), kSeqSlices.get(), kSeqGate.get(), kSeqSwing.get(), kSeqAccel.get(), kSeqSeed.get(), kTremShape.get(), kPitch.get(), kCurve.get(), kSweep.get(), kHp.get(), kNoise.get(), kBuild.get(), kDrive.get(), kDriveS.get(), kSize.get(),
                     kLength.get(), kTremWhen.get(), kFadeIn.get(), kFadeOut.get(), kPanW.get(), kPanS.get(), kTone.get(), kWidth.get(), kTremDepth.get(), kTremAccel.get(), kPhaserMix.get(), kChorusMix.get(), kEchoMix.get(),
                     kLowCut.get(), kLevel.get(), kEndFade.get(), kRepeats.get(), kFade.get(), kPan.get(), kRevLevel.get() })
        content.addAndMakeVisible (*k);

    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (A.getParameter (ids::rate))) rateBox.addItemList (c->choices, 1);
    content.addAndMakeVisible (rateBox);
    aRate = std::make_unique<CA> (A, ids::rate, rateBox);
    setHelp (rateBox, U8 ("VELOCIDAD: qué tan rápidas son las repeticiones como figura de nota (1/16 = cuatro por tiempo, 1/32 = ocho por tiempo)."));

    auto setupToggle = [&] (juce::ToggleButton& b, const juce::String& id, std::unique_ptr<BA>& att, const juce::String& help)
    {
        content.addAndMakeVisible (b);
        att = std::make_unique<BA> (A, id, b);
        setHelp (b, help);
    };
    setupToggle (loopBtn, ids::loop, aLoop, "REPETIR: la vista previa se repite en bucle hasta que la pares.");
    setupToggle (hostBtn, ids::bpmAuto, aHost, U8 ("DAW: toma el BPM de tu DAW. Apágalo (o arrastra la caja BPM) para ponerlo a mano."));
    setupToggle (fitBtn, ids::fit, aFit, U8 ("ENCAJAR AL COMPÁS: ajusta el largo del riser para que, soltándolo al INICIO de un compás de tu proyecto, termine justo en tu palabra. Solo funciona si grabaste la toma con el plugin con el DAW en reproducción."));
    setupToggle (tremBtn, ids::tremOn, aTrem, "PUMP ACTIVO: activa/desactiva el bombeo (se prende solo si tocas cualquier control del pump).");
    setupToggle (phaserBtn, ids::phaserOn, aPhaser, "PHASER: color con movimiento sobre el riser.");
    setupToggle (chorusBtn, ids::chorusOn, aChorus, "CHORUS: engrosa y ensancha el riser.");
    setupToggle (echoBtn, ids::echoOn, aEcho, "ECHO: eco ping-pong en 1/8 con puntillo, sincronizado al tempo.");
    setupToggle (reverseBtn, ids::reverse, aReverse, U8 ("REVERSA: toca cada repetición al revés."));
    setupToggle (accelBtn, ids::accel, aAccel, U8 ("ACELERAR: cada repetición llega más rápido que la anterior."));
    tremBtn.setButtonText ("PUMP ACTIVO");
    fitBtn.setButtonText (U8 ("ENCAJAR AL COMPÁS"));
    content.addAndMakeVisible (tabs);
    tabs.labels = juce::StringArray { "SONIDO + PUMP", "RISER", "MOVIMIENTO", "EFECTOS", "SALIDA" };
    tabs.tabIds = { 0, 2, 3, 4, 5 };
    tabs.onChange = [this] (int i) { curTab = i; updateVisibility(); };
    setHelp (tabs, U8 ("Pestañas: SONIDO (tamaño, tono, largo), PUMP (bombeo), RISER/STUTTER/PATRÓN (detalles), MOVIMIENTO (fade y paneo), EFECTOS y SALIDA."));
    tremBtn.getProperties().set ("prominent", true);

    for (auto* c : std::initializer_list<juce::Component*> { &header, &wave, &live, &bpmBox, &presetSel, &heartBtn, &favBar, &dice, &modeSel, &monitorSel, &listenSeg, &typeSel, &dragBtn, &panSel, &panView, &undoBtn, &redoBtn,
                                                              &captureBtn, &previewBtn, &clearBtn, &helpBtn, &shapeView, &lengthSeg, &waveSel, &rateSeg })
        content.addAndMakeVisible (*c);
    content.addChildComponent (helpOverlay);
    for (auto& d : dots) d->onOpen = [this] (HelpDot* h, const juce::String& t, const juce::String& b) { showBubble (h, t, b); };

    setHelp (captureBtn, U8 ("GRABAR: púlsalo, dale play a tu voz en el DAW y pulsa PARAR. El plugin encuentra las palabras solo."));
    setHelp (previewBtn, U8 ("ESCUCHAR: reproduce desde el marcador (la flechita blanca). También con la barra ESPACIO."));
    setHelp (clearBtn, "BORRAR: descarta la toma actual para grabar otra.");
    setHelp (helpBtn, U8 ("AYUDA: guía de todos los controles."));
    setHelp (dragBtn, U8 ("ARRASTRAR AL DAW: agarra este botón y suéltalo en tu lista de reproducción para dejar el riser como audio. Doble clic = guardar WAV."));
    setHelp (monitorSel, U8 ("MONITOR: SOLO PLUGIN = escuchas solo el plugin, CON TU MEZCLA = plugin + el audio de tu DAW, ANTES / DESPUÉS = palabra seca y luego el riser (solo con SOLO RISER)."));
    setHelp (listenSeg, U8 ("QUÉ ESCUCHAS: SOLO RISER = únicamente el riser. RISER + PALABRA = el riser y justo después solo la palabra elegida (el resto de la toma queda en silencio, así no se cuela). TODA LA TOMA = el riser y tu toma completa. Al arrastrar al DAW siempre sale solo el riser."));
    setHelp (kLength.get() ? *kLength : *kSize, U8 ("LARGO: cuánto dura el riser. Izquierda = más corto. Es el mismo valor que los botones LARGO."));
    setHelp (modeSel, "MODO: RISER arma un crecimiento largo desde tu palabra. STUTTERS repite un trocito.");
    setHelp (typeSel, U8 ("TIPO DE RISER: el motor de sonido (distinto de los PRESETS de arriba). Al cambiar de tipo las perillas vuelven a empezar limpias."));
    content.addAndMakeVisible (heartBtn); content.addAndMakeVisible (favBar);
    setHelp (heartBtn, U8 ("FAVORITO: guarda este sonido tal como lo dejaste (con todas tus perillas) en MIS FAVORITOS. Si ya es favorito, el corazón está lleno y otro clic lo quita. Los favoritos quedan guardados para todos tus proyectos."));
    setHelp (favBar, U8 ("MIS FAVORITOS: tus sonidos guardados. < > o la rueda pasan de uno a otro, clic abre la lista (ahí también puedes quitar)."));
    setHelp (presetSel, "PRESET: usa < > o la rueda del mouse para pasar de uno a otro. Clic en el nombre para ver la lista.");
    setHelp (dice, U8 ("AZAR: crea un sonido nuevo al azar. ¡Púlsalo hasta que te guste!"));
    setHelp (bpmBox, "BPM: tempo con el que se calcula el largo del riser. Arrastra arriba/abajo para cambiarlo, doble clic = seguir al DAW.");
    setHelp (wave, "Elige tu palabra en la barra de arriba. Haz clic en RESULTADO para escuchar desde cualquier punto. ESPACIO = play / pausa.");
    setHelp (live, "EN VIVO: espectro en tiempo real de lo que suena.");
    setHelp (shapeView, "FORMA DEL PUMP: arrastra izquierda/derecha = forma (suave a cuadrada), arriba/abajo = fuerza. Clic derecho = elegir forma. Doble clic = siguiente forma.");
    setHelp (waveSel, U8 ("FORMA: Onda (suave), Triángulo, Cuadrada (corte on/off), Pulso (golpes cortos), Sidechain (cae de golpe y sube)."));
    setHelp (rateSeg, U8 ("VELOCIDAD DEL PUMP: 1/4 = lento y pesado ... 1/64 = muy rápido. Sincronizado a tu BPM."));
    setHelp (lengthSeg, U8 ("LARGO DEL RISER en compases: ¼ = 1 tiempo, 1 = un compás, 4 = cuatro compases. Más corto = más fácil de encajar antes de tu palabra."));

    captureBtn.onClick = [this] { if (proc.isCapturing()) proc.stopCapture(); else proc.startCapture(); };
    previewBtn.onClick = [this] { proc.togglePlay(); };
    clearBtn.onClick = [this] { proc.clearTake(); };
    helpBtn.onClick = [this]
    {
        showBubble (nullptr, "GUIA RAPIDA",
            U8 ("1. GRABAR: pulsa GRABAR, dale play a tu voz (o a tu beat) en el DAW y pulsa PARAR.\n"
                "2. Elige la palabra: clic en ella, o arrastra un trozo. Los bordes gruesos se pueden mover. + / - hacen zoom.\n"
                "3. Pasa de preset con < > o pulsa el dado para uno nuevo, y ESCUCHAR (o la barra ESPACIO) para oírlo.\n"
                "4. Ajusta PUMP, TAMAÑO, TONO y LARGO hasta que te guste.\n"
                "5. Agarra ARRASTRAR AL DAW y suéltalo en tu lista de reproducción.\n\n"
                "Pasa el mouse sobre cualquier cosa para ver qué hace. Los ? de cada bloque explican más."));
    };
    dice.onClick = [this] { proc.randomize(); };
    captureBtn.setColour (juce::TextButton::buttonColourId, accent);
    previewBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c8f6a));
    clearBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a2570));
    helpBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a2570));

    content.addMouseListener (this, true);
    setWantsKeyboardFocus (true);

    {
        struct Q { const char* t; std::vector<juce::String> c; juce::uint32 col; int gl; };
        const Q qs[] = {
            { "RISER NORMAL",  { "TOP RISER" }, 0xff3a5bff, 0 },
            { "PUMP",          { "TOP PUMP" },              0xff1aa6d8, 1 },
            { "STUTTER BUILD", { "TOP BUILD" },                  0xff8a4dff, 2 },
            { "GATED",         { "TOP GATED" },                          0xff12a98a, 3 },
            { "STUTTERS",      { "TOP STUTTERS" },                       0xffe0407f, 4 },
            { "TAPE STOP",     { "TOP TAPE STOP" },                      0xffd9811a, 5 },
            { "PITCH SUBE", { "TOP SUBE" }, 0xff7a3cff, 6 },
            { "PITCH BAJA", { "TOP BAJA" }, 0xffb03cc8, 7 } 
            };
        for (auto& q : qs)
        {
            quick.push_back (std::make_unique<QuickStyle> (proc, juce::String (q.t), q.c, juce::Colour (q.col), q.gl));
            content.addAndMakeVisible (*quick.back());
        }
    }

    setResizable (true, true);
    setResizeLimits (420, 502, 1700, 2029);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    {   // open at a size that fits the screen (it can be shrunk much further by dragging the corner)
        float sc = 0.8f;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            sc = std::min ({ 0.8f, 0.88f * (float) d->userArea.getHeight() / (float) H, 0.95f * (float) d->userArea.getWidth() / (float) W });
        sc = std::max (0.5f, sc);
        int w0 = juce::roundToInt ((float) W * sc);
        auto sizeFile = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("IRK.STUDIOS").getChildFile ("riser_size.txt");
        int saved = proc.editorW;
        if (saved <= 0 && sizeFile.existsAsFile()) saved = sizeFile.loadFileAsString().getIntValue();
        if (saved > 0)                                                          // reopen at the size the user chose
        {
            w0 = juce::jlimit (420, 1700, saved);
            if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
                w0 = std::min ({ w0, (int) (0.95f * (float) d->userArea.getWidth()), (int) (0.95f * (float) d->userArea.getHeight() * (float) W / (float) H) });
            w0 = std::max (420, w0);
        }
        setSize (w0, juce::roundToInt ((float) w0 * (float) H / (float) W));
    }

    listenSeg.fontSize = 13.f;
    undoBtn.onClick = [this] { proc.undo(); };
    redoBtn.onClick = [this] { proc.redo(); };
    setHelp (undoBtn, U8 ("DESHACER (Ctrl + Z): vuelve al ajuste anterior: perillas, presets y selección. Guarda los últimos 80 cambios."));
    setHelp (redoBtn, U8 ("REHACER (Ctrl + Y): vuelve a lo que habías deshecho."));
    content.addAndMakeVisible (chopScaleSel);
    setHelp (chopScaleSel, U8 ("ESCALA: Libre = el pitch sube de forma continua; Menor / Mayor = cada repetición cae en una nota de esa escala (suena melódico); Quintas = solo quintas y octavas (estilo épico)."));
    setHelp (panSel, U8 ("PANEO: elige cómo viaja el riser entre izquierda y derecha. Apagado = al centro."));
    setHelp (panView, U8 ("Recorrido del riser entre izquierda (arriba) y derecha (abajo) durante su duración."));
    typeSel.onPick = [this] (int i) { proc.selectType (i); };
    typeSel.groups = { { 0, U8 ("RISERS") }, { 6, U8 ("REPETICIONES Y BUILDS (secuenciador)") }, { 10, U8 ("FRENO DE CINTA") },
                       { 11, U8 ("CHOPS Y PATRONES (secuenciador)") }, { 17, U8 ("BEAT - edita un beat que grabaste") }, { 21, U8 ("SUBIDA CLASICA: cortes que se repiten y suben de pitch") } };
    lastStutter = ! stutterMode(); lastSeq = ! seqType(); lastChop = ! chopType();   // force first layout
    applyMode();
    startTimerHz (30);
}

void IrkRiserAudioProcessorEditor::enablePump()
{
    if (auto* t = proc.apvts.getParameter (ids::tremOn))
        if (t->getValue() < 0.5f) { t->beginChangeGesture(); t->setValueNotifyingHost (1.f); t->endChangeGesture(); }
}

bool IrkRiserAudioProcessorEditor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::spaceKey) { if (wave.hoverTake) proc.playPiece(); else proc.togglePlay(); return true; }
    const bool mod = k.getModifiers().isCtrlDown() || k.getModifiers().isCommandDown();
    if (mod && (k.getKeyCode() == 'Z' || k.getKeyCode() == 'z'))
    {
        if (k.getModifiers().isShiftDown()) proc.redo(); else proc.undo();
        return true;
    }
    if (mod && (k.getKeyCode() == 'Y' || k.getKeyCode() == 'y')) { proc.redo(); return true; }
    return false;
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
    if (t != helpText) { helpText = t; repaint (0, (int) ((helpY - 4) * scale), getWidth(), getHeight()); }
}

void IrkRiserAudioProcessorEditor::mouseEnter (const juce::MouseEvent& e)
{
    showHelpFor (e.eventComponent);
    if (! hasKeyboardFocus (true)) grabKeyboardFocus();     // so the space bar works as soon as the mouse is over the plugin
}
void IrkRiserAudioProcessorEditor::mouseExit (const juce::MouseEvent&) { showHelpFor (nullptr); }

void IrkRiserAudioProcessorEditor::applyMode()
{
    const bool st = stutterMode(), sq = seqType(), ch = chopType();
    if (st == lastStutter && sq == lastSeq && ch == lastChop) return;
    const bool modeChanged = st != lastStutter;
    lastStutter = st; lastSeq = sq; lastChop = ch;
    if (modeChanged && ! firstLayout) proc.onModeChanged (st);     // keep presets and mode in step (arrows stay in this mode)
    firstLayout = false;
    if (ch && tabs.labels.size() == 5) { tabs.labels.add ("JUEGO"); tabs.tabIds.push_back (6); }
    if (! ch && tabs.labels.size() == 6) { tabs.labels.remove (5); tabs.tabIds.pop_back(); if (curTab == 6) curTab = 2; }
    tabs.labels.set (1, st ? "STUTTER" : (ch ? "PITCH" : (sq ? "PATRON" : "RISER")));
    updateVisibility();
    layoutControls();
    repaint();
}

void IrkRiserAudioProcessorEditor::commitSize()
{
    proc.editorW = sizeDirtyW;
    auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("IRK.STUDIOS").getChildFile ("riser_size.txt");
    f.getParentDirectory().createDirectory();
    f.replaceWithText (juce::String (sizeDirtyW));
}

void IrkRiserAudioProcessorEditor::updateVisibility()
{
    const bool st = lastStutter, sq = lastSeq;
    const int t = curTab;
    auto show = [] (std::initializer_list<juce::Component*> l, bool v) { for (auto* c : l) c->setVisible (v); };
    // tab 0: sound (top) + pump (bottom), always together
    show ({ kSize.get(), kTone.get(), kPanSt.get() }, t == 0);
    kBuild->setVisible (t == 0 && ! st && ! sq);
    kRevLevel->setVisible (t == 0 && (st || sq));
    kLength->setVisible (false);
    lengthSeg.setVisible (t == 0 && ! st);
    show ({ &shapeView, &waveSel, &tremBtn, &rateSeg, kTremDepth.get(), kTremShape.get(), kTremAccel.get(), kTremWhen.get() }, t == 0);
    // tab 2: riser / stutter / sequencer details
    const bool ch = lastChop;
    show ({ kPitch.get() }, t == 2 && ! st && ! ch);
    show ({ kSweep.get(), kHp.get(), kNoise.get() }, t == 2 && ! st);
    show ({ kCurve.get() }, t == 2 && ! st && (! sq || ch));
    show ({ kDrive.get(), kWidth.get() }, t == 2 && ! st && ! sq);
    show ({ kSeqDens.get(), kSeqSlices.get(), kSeqGate.get(), kSeqSwing.get(), kSeqAccel.get(), kSeqSeed.get() }, t == 2 && sq && ! ch);
    show ({ kChopJit.get(), kChopChaos.get(), kChopRat.get(), kChopRest.get(), kChopSlice.get(), kChopZig.get() }, t == 6 && ch);
    if (t == 6 && ch) kSeqSeed->setVisible (true);
    show ({ kChopN.get(), kChopSemis.get(), kChopGlide.get(), kChopShrink.get(), kFade.get(), kPan.get() }, t == 2 && ch);
    show ({ kRepeats.get(), kDriveS.get(), &rateBox, &accelBtn }, t == 2 && st);
    show ({ kFade.get(), kPan.get() }, t == 2 && (st || ch));
    reverseBtn.setVisible ((t == 2 && st) || (t == 0 && ch));
    chopScaleSel.setVisible (t == 0 && ch);
    // tab 3: movement
    show ({ kFadeIn.get(), kFadeOut.get(), &panView, &panSel, kPanW.get(), kPanS.get() }, t == 3);
    // tab 4: effects, tab 5: output
    show ({ &phaserBtn, kPhaserMix.get(), &chorusBtn, kChorusMix.get(), &echoBtn, kEchoMix.get() }, t == 4);
    show ({ kLowCut.get(), kLevel.get(), kEndFade.get() }, t == 5);
    typeSel.setVisible (! st);
    // help dots: one per tab
    for (auto& d : dots) d->setVisible (false);
    if (t == 0) { dots[1]->setVisible (true); dots[0]->setVisible (true); }
    else dots[t == 1 ? 0 : t == 2 ? (sq ? 5 : 2) : t == 3 ? 6 : t == 4 ? 3 : t == 5 ? 4 : 5]->setVisible (true);
    for (size_t k = 0; k < tabs.tabIds.size(); ++k) if (tabs.tabIds[k] == t) tabs.index = (int) k;
    layoutControls();
    repaint();
}

void IrkRiserAudioProcessorEditor::layoutControls()
{
    const bool st = lastStutter, sq = lastSeq, ch = lastChop;
    cards.clear(); captions.clear();

    content.setBounds (0, 0, W, H);
    header.setBounds (0, 0, W, 78);
    modeSel.setBounds (300, 25, 150, 28);
    bpmBox.setBounds (462, 17, 62, 44);
    hostBtn.setBounds (530, 28, 60, 22);
    presetSel.setBounds (596, 20, 184, 50);
    heartBtn.setBounds (784, 23, 42, 44);
    dice.setBounds (830, 23, 46, 44);

    wave.setBounds (24, 86, 852, 250);
    typeSel.setBounds (24 + 852 - 252, 86 + 150, 240, 22);
    if (! st) captions.push_back ({ "TIPO DE RISER  (motor)", 24 + 852 - 252 - 150, 86 + 155, 148 });
    live.setBounds (24, 342, 852, 32);

    // transport
    const int ty = 382;
    captureBtn.setBounds (24, ty, 130, 38);
    previewBtn.setBounds (160, ty, 120, 38);
    clearBtn.setBounds (286, ty, 64, 38);
    loopBtn.setBounds (358, ty + 8, 88, 22);
    listenSeg.setBounds (452, ty + 1, 376, 36);
    helpBtn.setBounds (836, ty, 40, 38);
    dragBtn.setBounds (24, ty + 48, 852, 64);                  // big and wide, with free space around it: hard to miss
    monitorSel.setBounds (24, ty + 126, 330, 30);
    fitBtn.setBounds (372, ty + 129, 190, 24);
    undoBtn.setBounds (684, ty + 126, 94, 30);
    redoBtn.setBounds (782, ty + 126, 94, 30);
    helpOverlay.setBounds (24, 86, 852, 700);

    // quick style boxes
    const int qy = ty + 170;
    for (int i = 0; i < 8; ++i) quick[(size_t) i]->setBounds (24 + (i % 4) * 215, qy + (i / 4) * 54, 207, 46);

    // tab strip + one panel
    favBar.setBounds (24, qy + 106, 852, 38);
    const int tabY = qy + 152, tabH = 34;
    tabs.setBounds (24, tabY, 852, tabH);
    const int py = tabY + tabH, ph = 304;
    if (curTab != 0) cards.push_back ({ "", { 24, py, 852, ph } });
    const int x0 = 38, y0 = py + 20, kh = 190;
    for (auto& d : dots) d->setBounds (24 + 852 - 30, py + 6, 20, 20);

    // ---- main tab: SONIDO on top of PUMP, both always in view
    {
        const int ya = py + 8, yb = py + 154;
        if (curTab == 0)
        {
            cards.push_back ({ "SONIDO", { 24, py + 4, 852, 142 } });
            cards.push_back ({ "PUMP", { 24, py + 150, 852, 152 } });
            dots[1]->setBounds (24 + 852 - 28, py + 8, 20, 20);
            dots[0]->setBounds (24 + 852 - 28, py + 154, 20, 20);
        }
        const int mx = 52;
        kSize->setBounds (mx, ya, 106, 134); kTone->setBounds (mx + 110, ya, 106, 134);
        kBuild->setBounds (mx + 220, ya, 106, 134); kRevLevel->setBounds (mx + 220, ya, 106, 134);
        kPanSt->setBounds (mx + 330, ya, 106, 134);
        kLength->setBounds (0, 0, 1, 1);
        if (! st)
        {
            if (curTab == 0) captions.push_back ({ "LARGO  (compases)", 504, ya + 2, 200 });
            lengthSeg.setBounds (504, ya + 22, 360, 32);
            secsPos = { 656, ya + 4 };
        }
        else secsPos = { -999, -999 };
        if (ch && curTab == 0) captions.push_back ({ "ESCALA DE LA SUBIDA", 504, ya + 66, 270 });
        chopScaleSel.setBounds (504, ya + 84, 170, 30);
        if (ch) reverseBtn.setBounds (684, ya + 84, 170, 30);

        shapeView.setBounds (mx, yb + 2, 130, 58);
        waveSel.setBounds (mx, yb + 64, 130, 28);
        tremBtn.setBounds (mx, yb + 96, 130, 36);
        kTremDepth->setBounds (196, yb, 98, 138);  kTremShape->setBounds (296, yb, 98, 138);
        kTremAccel->setBounds (396, yb, 98, 138);  kTremWhen->setBounds (496, yb, 98, 138);
        if (curTab == 0) captions.push_back ({ "VELOCIDAD DEL PUMP", 606, yb + 4, 250 });
        rateSeg.setBounds (606, yb + 24, 258, 34);
    }

    // 2 RISER / STUTTER / PATTERN
    if (ch)
    {
        Knob* ks[] = { kChopN.get(), kChopSemis.get(), kChopGlide.get(), kChopShrink.get(), kCurve.get(), kFade.get(), kPan.get(), kSweep.get(), kHp.get(), kNoise.get() };
        for (int i = 0; i < 10; ++i) ks[i]->setBounds (36 + 82 * i, y0, 82, kh);
    }
    else if (sq)
    {
        Knob* ks[] = { kSeqDens.get(), kSeqSlices.get(), kSeqGate.get(), kSeqSwing.get(), kSeqAccel.get(), kSeqSeed.get(), kPitch.get(), kSweep.get(), kHp.get(), kNoise.get() };
        for (int i = 0; i < 10; ++i) ks[i]->setBounds (36 + 82 * i, y0, 82, kh);
    }
    else
    {
        Knob* ks[] = { kPitch.get(), kCurve.get(), kSweep.get(), kHp.get(), kNoise.get(), kDrive.get(), kWidth.get() };
        for (int i = 0; i < 7; ++i) ks[i]->setBounds (x0 + 118 * i, y0, 114, kh);
    }
    captions.push_back ({ st && curTab == 2 ? "VELOCIDAD" : "", 38, y0 + 4, 140 });
    rateBox.setBounds (x0, y0 + 24, 150, 30);
    accelBtn.setBounds (x0, y0 + 104, 150, 26);
    kRepeats->setBounds (x0 + 180, y0, 128, kh); kDriveS->setBounds (x0 + 600, y0, 128, kh);
    if (st)
    {
        reverseBtn.setBounds (x0, y0 + 70, 150, 26);
        kFade->setBounds (x0 + 320, y0, 128, kh); kPan->setBounds (x0 + 460, y0, 128, kh);
    }

    // 6 JUEGO (chop only)
    {
        Knob* js[] = { kChopJit.get(), kChopChaos.get(), kChopRat.get(), kChopRest.get(), kChopSlice.get(), kChopZig.get(), kSeqSeed.get() };
        for (int i = 0; i < 7; ++i) js[i]->setBounds (x0 + 118 * i, y0, 114, kh);
    }

    // 3 MOVEMENT
    kFadeIn->setBounds (x0, y0, 120, kh);  kFadeOut->setBounds (x0 + 126, y0, 120, kh);
    if (curTab == 3) captions.push_back ({ "PANEO  (recorrido izquierda - derecha)", 300, y0 - 2, 300 });
    panView.setBounds (300, y0 + 18, 300, 66);
    panSel.setBounds (300, y0 + 94, 300, 32);
    kPanW->setBounds (x0 + 590, y0, 120, kh); kPanS->setBounds (x0 + 716, y0, 112, kh);

    // 4 EFFECTS
    phaserBtn.setBounds (x0, y0 + 56, 120, 36);   kPhaserMix->setBounds (x0 + 126, y0, 128, kh);
    chorusBtn.setBounds (x0 + 284, y0 + 56, 120, 36); kChorusMix->setBounds (x0 + 410, y0, 128, kh);
    echoBtn.setBounds (x0 + 568, y0 + 56, 120, 36);   kEchoMix->setBounds (x0 + 694, y0, 128, kh);

    // 5 OUTPUT
    kLowCut->setBounds (x0, y0, 140, kh); kLevel->setBounds (x0 + 160, y0, 140, kh); kEndFade->setBounds (x0 + 320, y0, 140, kh);

    helpBtn.toFront (false);
}

void IrkRiserAudioProcessorEditor::resized()
{
    scale = (float) getWidth() / (float) W;
    if (getWidth() > 0 && isShowing() && getPeer() != nullptr) { sizeDirtyAt = juce::Time::getMillisecondCounter() | 1u; sizeDirtyW = getWidth(); }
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
        if (c.title.isNotEmpty())
        {
            const auto sr = c.r.toFloat();
            g.setColour (cyan.withAlpha (0.14f)); g.fillRoundedRectangle (sr.getX() + 3.f, sr.getY() + 3.f, 22.f, sr.getHeight() - 6.f, 9.f);
            g.saveState();
            g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, sr.getX() + 14.f, sr.getCentreY()));
            g.setColour (juce::Colours::white); g.setFont (font (13.f, true));
            g.drawText (c.title, (int) (sr.getX() + 14.f - sr.getHeight() * 0.5f), (int) (sr.getCentreY() - 9.f), (int) sr.getHeight(), 18, juce::Justification::centred);
            g.restoreState();
        }
    }
    g.setFont (font (12.5f, true));
    for (auto& c : captions)
    {
        g.setColour (cyan.withAlpha (0.15f)); g.drawText (c.text, c.x, c.y - 1, c.w, 15, juce::Justification::centredLeft);
        g.setColour (juce::Colours::white); g.drawText (c.text, c.x, c.y - 1, c.w, 14, juce::Justification::centredLeft);
    }

    if (! lastStutter && curTab == 0)
    {   // riser length in seconds, next to the LARGO selector
        static const double beats[10] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 };
        const double secs = beats[juce::jlimit (0, 9, (int) proc.apvts.getRawParameterValue (ids::length)->load())] * 60.0 / std::max (20.0, proc.effectiveBpm());
        g.setColour (cyan); g.setFont (font (12.5f, true));
        g.drawText ("= " + juce::String (secs, 1) + " s", secsPos.x, secsPos.y, 208, 16, juce::Justification::centredRight);
    }
    // help bar
    const juce::Rectangle<float> hb (24.f, (float) helpY, 852.f, 30.f);
    g.setColour (juce::Colour (0xff070b30)); g.fillRoundedRectangle (hb, 9.f);
    g.setColour (stroke); g.drawRoundedRectangle (hb.reduced (0.5f), 9.f, 1.f);
    g.setColour (cyan); g.fillRoundedRectangle (hb.getX() + 10.f, hb.getY() + 8.f, 3.f, 14.f, 1.5f);
    g.setColour (text); g.setFont (font (11.5f, true));
    g.setFont (font (10.5f, true));
    g.drawFittedText (helpText, (int) hb.getX() + 22, (int) hb.getY(), 700, 30, juce::Justification::centredLeft, 2);
    g.setColour (dim); g.setFont (font (9.f, true));
    g.drawText ("IRK RISER v1.4", (int) hb.getRight() - 120, (int) hb.getY(), 110, 30, juce::Justification::centredRight);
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

    captureBtn.setButtonText (cap ? "PARAR  " + juce::String (proc.captureSeconds(), 1) + " s" : "GRABAR");
    captureBtn.setColour (juce::TextButton::buttonColourId, cap ? hot : accent);
    previewBtn.setButtonText (prev ? "PAUSA" : "ESCUCHAR");
    previewBtn.setColour (juce::TextButton::buttonColourId, prev ? juce::Colour (0xffb8862a) : juce::Colour (0xff1c8f6a));
    previewBtn.setEnabled (proc.hasOutput());
    {
        const bool autoB = proc.apvts.getRawParameterValue (ids::bpmAuto)->load() > 0.5f;
        const double hb = proc.getHostBpm();
        hostBtn.setButtonText ((! autoB && hb > 20.0) ? "DAW " + juce::String (juce::roundToInt (hb)) : juce::String ("DAW"));
    }
    tremBtn.setButtonText (proc.apvts.getRawParameterValue (ids::tremOn)->load() > 0.5f ? "PUMP ACTIVO" : "PUMP APAGADO");
    undoBtn.setEnabled (proc.canUndo()); redoBtn.setEnabled (proc.canRedo());
    panView.repaint();
    shapeView.repaint();
    dragBtn.repaint();
    if (sizeDirtyAt != 0 && juce::Time::getMillisecondCounter() - sizeDirtyAt > 700 && isShowing()) { commitSize(); sizeDirtyAt = 0; }
    bpmBox.repaint();
    presetSel.repaint();
    heartBtn.repaint();
    favBar.repaint();
}
