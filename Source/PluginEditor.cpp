#include "PluginEditor.h"
using namespace irkcolours;

//==============================================================================
IRKLookAndFeel::IRKLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, panel2);
    setColour (juce::ComboBox::outlineColourId, accent.withAlpha (0.5f));
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, glow);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId, panel2);
    setColour (juce::TextButton::textColourOffId, glow);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
}

void IRKLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                       float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    g.setColour (panel2);
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path val;
    val.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, angle, true);
    for (int i = 3; i >= 1; --i) // brillo
    {
        g.setColour (accent.withAlpha (0.07f));
        g.strokePath (val, juce::PathStrokeType (4.0f + (float) i * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (accent);
    g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = r * 0.68f;
    g.setGradientFill (juce::ColourGradient (panel2.brighter (0.25f), c.x, c.y - kr, panel, c.x, c.y + kr, false));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (accent.withAlpha (0.35f));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -kr + 3.0f, 3.0f, kr * 0.42f, 1.5f);
    g.setColour (glow);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

//==============================================================================
ScopeView::ScopeView (IRKTapProcessor& p) : proc (p) { startTimerHz (60); }

void ScopeView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (panel, 0.0f, 0.0f, bg, 0.0f, b.getBottom(), false));
    g.fillRoundedRectangle (b, 10.0f);
    g.setColour (accent.withAlpha (0.25f));
    g.drawRoundedRectangle (b.reduced (0.5f), 10.0f, 1.0f);

    auto area = b.reduced (12.0f, 10.0f);
    const float midY = area.getCentreY();
    const float half = area.getHeight() * 0.5f;

    g.setColour (dim.withAlpha (0.35f));
    g.drawHorizontalLine ((int) midY, area.getX(), area.getRight());

    auto dbToNorm = [] (float amp)
    {
        const float db = 20.0f * std::log10 (juce::jmax (amp, 1.0e-5f));
        return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    };

    // Línea de threshold
    const float thr = proc.apvts.getRawParameterValue ("threshold")->load();
    const float tn = juce::jlimit (0.0f, 1.0f, (thr + 60.0f) / 60.0f);
    g.setColour (glow.withAlpha (0.55f));
    for (float x = area.getX(); x < area.getRight(); x += 8.0f)
    {
        g.fillRect (x, midY - tn * half, 4.0f, 1.0f);
        g.fillRect (x, midY + tn * half, 4.0f, 1.0f);
    }

    // Último golpe: fuerza (0-127) y capa
    {
        const unsigned hc = proc.hitCount.load (std::memory_order_relaxed);
        if (hc != lastCount) { lastCount = hc; flash = 1.0f; } else flash *= 0.92f;
        const float v = proc.lastVelocity.load (std::memory_order_relaxed);
        juce::String t = hc == 0 ? juce::String ("WAITING FOR HITS")
                                 : "VEL " + juce::String ((int) std::round (v * 127.0f)) + "   "
                                       + (v < 0.34f ? "SOFT" : (v < 0.67f ? "MID" : "HARD"));
        g.setColour (dim.interpolatedWith (glow, flash));
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText (t, b.reduced (18.0f, 14.0f).removeFromTop (18.0f), juce::Justification::centredRight);
    }

    const unsigned size = IRKTapProcessor::kScopeSize;
    const unsigned w = proc.scopeWrite.load (std::memory_order_acquire);
    const float bw = area.getWidth() / (float) size;

    for (unsigned i = 0; i < size; ++i)
    {
        const unsigned idx = (w + i) & (size - 1); // de más antiguo a más reciente
        const float peak = proc.scopePeaks[idx].load (std::memory_order_relaxed);
        const float hit  = proc.scopeHits[idx].load (std::memory_order_relaxed);
        const float x = area.getX() + (float) i * bw;
        const float age = 0.25f + 0.75f * (float) i / (float) size;

        const float a = dbToNorm (peak) * half;
        g.setColour (accent.withAlpha (age));
        g.fillRect (x, midY - a, juce::jmax (1.0f, bw - 0.5f), juce::jmax (1.0f, a * 2.0f));

        if (hit > 0.0f)
        {
            g.setColour (glow.withAlpha (0.18f + 0.15f * age));
            g.fillRect (x - 3.0f, area.getY(), 7.0f, area.getHeight());
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            const float hh = (0.25f + 0.75f * hit) * half;
            g.fillRect (x, midY - hh, 2.0f, hh * 2.0f);
        }
    }
}

//==============================================================================
IRKTapEditor::IRKTapEditor (IRKTapProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p), scope (p)
{
    setLookAndFeel (&laf);
    setSize (800, 470);

    addAndMakeVisible (scope);

    addKnob (kInput,     "INPUT",     "input",     " dB");
    addKnob (kThreshold, "THRESHOLD", "threshold", " dB");
    addKnob (kHold,      "HOLD",      "hold",      " ms");
    addKnob (kCurve,     "CURVE",     "curve",     "");
    addKnob (kLeveling,  "LEVELING",  "leveling",  "");
    addKnob (kMix,       "MIX",       "mix",       "");
    addKnob (kOutput,    "OUTPUT",    "output",    " dB");

    for (auto* k : { &kLeveling, &kMix })
    {
        k->slider.textFromValueFunction = [] (double v) { return juce::String ((int) std::round (v * 100.0)) + " %"; };
        k->slider.valueFromTextFunction = [] (const juce::String& t) { return t.getDoubleValue() / 100.0; };
        k->slider.updateText();
    }

    addAndMakeVisible (instrumentBox);
    addAndMakeVisible (folderButton);
    addAndMakeVisible (rescanButton);

    // El instrumento es un parámetro entero (índice); la lista de nombres viene del banco cargado.
    instrumentAttach = std::make_unique<juce::ParameterAttachment> (*proc.apvts.getParameter ("instrument"),
        [this] (float v)
        {
            if (instrumentBox.getNumItems() > 0)
                instrumentBox.setSelectedItemIndex (juce::jlimit (0, instrumentBox.getNumItems() - 1, (int) std::round (v)),
                                                    juce::dontSendNotification);
        });
    instrumentBox.onChange = [this]
    {
        const int i = instrumentBox.getSelectedItemIndex();
        if (i >= 0) instrumentAttach->setValueAsCompleteGesture ((float) i);
    };

    folderButton.onClick = []
    {
        auto f = IRKTapProcessor::getInstrumentsFolder();
        f.createDirectory();
        f.startAsProcess();
    };
    rescanButton.onClick = [this] { proc.reloadBank(); };

    refreshInstruments();
    startTimerHz (4);
}

IRKTapEditor::~IRKTapEditor() { stopTimer(); setLookAndFeel (nullptr); }

void IRKTapEditor::timerCallback()
{
    if (proc.getBankVersion() != shownBankVersion) refreshInstruments();
}

void IRKTapEditor::refreshInstruments()
{
    shownBankVersion = proc.getBankVersion();
    const auto names = proc.getInstrumentNames();
    instrumentBox.clear (juce::dontSendNotification);
    for (int i = 0; i < names.size(); ++i) instrumentBox.addItem (names[i], i + 1);
    instrumentBox.setTextWhenNothingSelected ("Loading sounds...");
    if (names.size() > 0)
    {
        const int sel = (int) proc.apvts.getRawParameterValue ("instrument")->load();
        instrumentBox.setSelectedItemIndex (juce::jlimit (0, names.size() - 1, sel), juce::dontSendNotification);
    }
}

void IRKTapEditor::addKnob (Knob& k, const juce::String& name, const juce::String& id, const juce::String& suffix)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
    k.slider.setTextValueSuffix (suffix);
    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, dim);
    k.label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);

    k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
    if (auto* prm = proc.apvts.getParameter (id))
        k.slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
}

void IRKTapEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    g.setGradientFill (juce::ColourGradient (accent.withAlpha (0.18f), 0.0f, 0.0f, juce::Colours::transparentBlack, 0.0f, 140.0f, false));
    g.fillRect (0, 0, getWidth(), 140);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText ("IRK TAP", 24, 14, 200, 34, juce::Justification::centredLeft);
    g.setColour (glow);
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.drawText ("IRK STUDIOS  -  TABLETOP PERCUSSION", 26, 46, 300, 16, juce::Justification::centredLeft);

    g.setColour (dim);
    g.drawText ("INSTRUMENT", getWidth() - 214, 14, 190, 14, juce::Justification::centredRight);
}

void IRKTapEditor::resized()
{
    auto area = getLocalBounds().reduced (20, 0);
    area.removeFromTop (16);
    instrumentBox.setBounds (getWidth() - 214, 30, 190, 28);
    rescanButton.setBounds (getWidth() - 214 - 8 - 66, 30, 66, 28);
    folderButton.setBounds (getWidth() - 214 - 8 - 66 - 6 - 66, 30, 66, 28);
    area.removeFromTop (54);

    scope.setBounds (area.removeFromTop (210));
    area.removeFromTop (14);

    auto row = area;
    const int cw = row.getWidth() / 7;
    Knob* knobs[] = { &kInput, &kThreshold, &kHold, &kCurve, &kLeveling, &kMix, &kOutput };
    for (auto* k : knobs)
    {
        auto col = row.removeFromLeft (cw);
        k->label.setBounds (col.removeFromBottom (20));
        k->slider.setBounds (col.reduced (4, 0));
    }
}
