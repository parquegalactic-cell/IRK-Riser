#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace irkui
{
const juce::Colour bg       (0xff050912);
const juce::Colour panel    (0xff0c1430);
const juce::Colour panel2   (0xff101b40);
const juce::Colour stroke   (0xff22346b);
const juce::Colour accent   (0xff2f7bff);
const juce::Colour cyan     (0xff31d6ff);
const juce::Colour text     (0xffcfdcff);
const juce::Colour dim      (0xff6578a8);
const juce::Colour hot      (0xffff4d6a);

inline juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
}

class IrkLookAndFeel : public juce::LookAndFeel_V4
{
public:
    IrkLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return irkui::font (12.f, true); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getPopupMenuFont() override { return irkui::font (13.f, true); }
};

// ---- a rotary knob with caption + value readout, attached to a parameter
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& title,
          std::function<juce::String (double)> fmt);
    void resized() override;
private:
    juce::Slider slider;
    juce::Label name, value;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

// ---- segmented selector for a choice parameter
class Segmented : public juce::Component
{
public:
    Segmented (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::StringArray labels);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::StringArray labels;
    int index = 0;
    juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
};

// ---- "<  NAME  >" selector for a choice parameter (riser type)
class ArrowSelector : public juce::Component
{
public:
    ArrowSelector (juce::AudioProcessorValueTreeState& apvts, const juce::String& id);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    juce::StringArray choices;
    int index = 0;
    juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
    void setIndex (int i);
};

// ---- preset selector "<  NAME  >"
class PresetSelector : public juce::Component
{
public:
    explicit PresetSelector (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    IrkRiserAudioProcessor& proc;
};

// ---- BPM box (drag up/down to change, host sync toggle lives next to it)
class BpmBox : public juce::Component
{
public:
    explicit BpmBox (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { startBpm = proc.effectiveBpm(); (void) e; }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    IrkRiserAudioProcessor& proc;
    double startBpm = 120.0;
    void setBpm (double v);
};

// ---- waveform display: captured take (select a word / drag a region) + generated riser
class WaveView : public juce::Component
{
public:
    explicit WaveView (IrkRiserAudioProcessor& p) : proc (p) {}
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    IrkRiserAudioProcessor& proc;
    IrkRiserAudioProcessor::UiSnapshot ui;
    juce::Rectangle<float> takeLane() const { return { 10.f, 30.f, (float) getWidth() - 20.f, 92.f }; }
    juce::Rectangle<float> outLane() const { return { 10.f, 134.f, (float) getWidth() - 20.f, (float) getHeight() - 144.f }; }
    float sampleToX (size_t s) const;
    size_t xToSample (float x) const;
    enum class Drag { None, A, B, New } drag = Drag::None;
    size_t anchor = 0;
    bool moved = false;
};

// ---- "drag to DAW" button: exports a WAV and starts an external file drag
class DragButton : public juce::Component
{
public:
    explicit DragButton (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    IrkRiserAudioProcessor& proc;
    bool hover = false, dragging = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

// ------------------------------------------------------------------------------------------------
class IrkRiserAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     public juce::FileDragAndDropTarget,
                                     private juce::Timer
{
public:
    explicit IrkRiserAudioProcessorEditor (IrkRiserAudioProcessor&);
    ~IrkRiserAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    void timerCallback() override;
    void layoutControls();
    void applyMode();
    bool stutterMode() const { return proc.apvts.getRawParameterValue (ids::mode)->load() > 0.5f; }

    struct Card { juce::String title; juce::Rectangle<int> r; int mode; };   // mode: -1 both, 0 riser, 1 stutter
    struct Caption { juce::String text; int x, y, w, mode; };

    IrkRiserAudioProcessor& proc;
    IrkLookAndFeel laf;
    juce::Component content;
    std::vector<Card> cards;
    std::vector<Caption> captions;

    WaveView wave;
    BpmBox bpmBox;
    PresetSelector presetSel;
    Segmented modeSel, monitorSel;
    ArrowSelector typeSel;
    DragButton dragBtn;
    juce::TextButton captureBtn { "CAPTURE" }, previewBtn { "PREVIEW" }, clearBtn { "CLEAR" };
    juce::ToggleButton loopBtn { "LOOP" }, hostBtn { "HOST" }, dryBtn { "DRY WORD AT END" }, tremBtn { "ON" },
        phaserBtn { "PHASER" }, chorusBtn { "CHORUS" }, reverseBtn { "REVERSE" }, accelBtn { "ACCEL x2" };
    juce::ComboBox lengthBox, tremRateBox, rateBox;

    std::unique_ptr<Knob> kPitch, kSweep, kNoise, kBuild, kSize, kTone, kWidth, kTremDepth, kTremAccel,
        kPhaserMix, kChorusMix, kLowCut, kLevel, kRepeats, kFade, kPan, kRevLevel;

    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<BA> aLoop, aHost, aDry, aTrem, aPhaser, aChorus, aReverse, aAccel;
    std::unique_ptr<CA> aLength, aTremRate, aRate;

    uint32_t lastVersion = 0xffffffff;
    bool lastStutter = false;
    float scale = 1.f;
    static constexpr int W = 800, H = 740;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IrkRiserAudioProcessorEditor)
};
