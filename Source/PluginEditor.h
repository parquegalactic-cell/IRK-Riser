#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace irkui
{
// brand electric blue taken from the IRK.STUDIOS logo, plus neon cyan highlights
const juce::Colour brand    (0xff2d08ff);
const juce::Colour bg       (0xff03041a);
const juce::Colour panel    (0xff0a0f3a);
const juce::Colour panel2   (0xff111a56);
const juce::Colour stroke   (0xff2b3a9e);
const juce::Colour accent   (0xff3a5bff);
const juce::Colour cyan     (0xff35d8ff);
const juce::Colour text     (0xffd6e0ff);
const juce::Colour dim      (0xffaebcf5);
const juce::Colour hot      (0xffff4d6a);

inline juce::Font font (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
inline void setHelp (juce::Component& c, const juce::String& t) { c.getProperties().set ("help", t); }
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

// ---- rotary knob + caption + value readout, attached to a parameter
class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, const juce::String& title,
          std::function<juce::String (double)> fmt, const juce::String& help);
    void resized() override;
    void paint (juce::Graphics&) override;
    void setTicks (int n);                         // dots around the knob (useful stops)
    std::function<void()> onTouch;                 // called when the user starts dragging
private:
    juce::Slider slider;
    juce::Label name, value;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class Segmented : public juce::Component
{
public:
    Segmented (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, juce::StringArray labels);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::function<void()> onTouch;
    float fontSize = 10.5f;
private:
    juce::StringArray labels;
    int index = 0;
    juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
};

class TabStrip : public juce::Component
{
public:
    juce::StringArray labels;
    std::vector<int> tabIds;
    int index = 0;
    std::function<void (int)> onChange;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int n = std::max (1, labels.size());
        const int i = juce::jlimit (0, n - 1, (int) (e.position.x / ((float) getWidth() / (float) n)));
        if (i != index) { index = i; if (onChange) onChange (i < (int) tabIds.size() ? tabIds[(size_t) i] : i); repaint(); }
    }
};

class ArrowSelector : public juce::Component
{
public:
    ArrowSelector (juce::AudioProcessorValueTreeState& apvts, const juce::String& id);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    std::vector<std::pair<int, juce::String>> groups;   // optional section headers for the popup list
    std::function<void (int)> onPick;                   // if set, replaces writing the parameter directly
private:
    juce::StringArray choices;
    int index = 0;
    juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
    void setIndex (int i);
};

class PresetSelector : public juce::Component
{
public:
    explicit PresetSelector (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    IrkRiserAudioProcessor& proc;
};

juce::Path heartPath (juce::Rectangle<float> r);

// the heart: saves the current sound as a favourite (filled = this exact sound is already a favourite)
class HeartButton : public juce::Component
{
public:
    explicit HeartButton (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { proc.toggleFavNow(); repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    IrkRiserAudioProcessor& proc;
    bool hover = false;
};

// the favourites bar: big, pink, impossible to miss. < > step through the hearts, click opens the list
class FavBar : public juce::Component
{
public:
    explicit FavBar (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    IrkRiserAudioProcessor& proc;
    bool hover = false;
};

class DiceButton : public juce::Component
{
public:
    std::function<void()> onClick;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    bool hover = false;
};

// quick access box: a family of presets (Suaves, Pump, Stutter Build...) with < > inside it
class QuickStyle : public juce::Component
{
public:
    QuickStyle (IrkRiserAudioProcessor& p, const juce::String& title, std::vector<juce::String> cats, juce::Colour col, int glyph);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    IrkRiserAudioProcessor& proc;
    juce::String title;
    std::vector<juce::String> cats;
    juce::Colour col;
    int glyph = 0;
    bool hover = false;
    int firstIndex() const;
};

class BpmBox : public juce::Component
{
public:
    explicit BpmBox (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { startBpm = proc.effectiveBpm(); }
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    IrkRiserAudioProcessor& proc;
    double startBpm = 120.0;
    void setBpm (double v);
};

// ---- header band with the IRK.STUDIOS logo, glowing with the live audio level
class HeaderBar : public juce::Component
{
public:
    HeaderBar();
    void paint (juce::Graphics&) override;
    float energy = 0.f;
private:
    juce::Image logo;
};

// ---- live spectrum + scope of whatever the plugin outputs
class LiveView : public juce::Component
{
public:
    explicit LiveView (IrkRiserAudioProcessor& p);
    void tick();
    void paint (juce::Graphics&) override;
    float energy() const { return smoothEnergy; }
private:
    static constexpr int kFftOrder = 11, kFftSize = 1 << kFftOrder, kBands = 76;
    IrkRiserAudioProcessor& proc;
    juce::dsp::FFT fft { kFftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) kFftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, kFftSize> timeData {};
    std::array<float, kFftSize * 2> fftData {};
    std::array<float, kBands> level {}, peak {};
    std::array<float, 512> scope {};
    float smoothEnergy = 0.f;
};

// ---- waveform display: captured take (select a word / drag a region) + generated riser (click to seek)
class WaveView : public juce::Component
{
public:
    explicit WaveView (IrkRiserAudioProcessor& p);
    void refresh();
    void resized() override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverX = -1.f; hoverTake = false; }
    void mouseDoubleClick (const juce::MouseEvent&) override;
    bool hoverTake = false;                    // mouse is over the take lane (space bar then plays the piece)
    juce::TextButton pieceBtn { "ESCUCHAR TROZO" };
private:
    IrkRiserAudioProcessor& proc;
    IrkRiserAudioProcessor::UiSnapshot ui;
    juce::Rectangle<float> takeLane() const { return { 10.f, 26.f, (float) getWidth() - 20.f, 54.f }; }
    juce::Rectangle<float> outLane() const { return { 10.f, 98.f, (float) getWidth() - 20.f, 54.f }; }
    juce::Rectangle<float> riserLane() const { return { 10.f, 172.f, (float) getWidth() - 20.f, (float) getHeight() - 182.f }; }
    float sampleToX (size_t s) const;
    size_t xToSample (float x) const;
    // zoom of the take lane (domain = take samples + the 'pre' lead-in, same units as sampleToX)
    double v0 = 0.0, v1 = 0.0;                 // v1 <= v0 -> whole take
    size_t lastTakeLen = 0;
    bool zoomed() const { return v1 > v0; }
    void viewRange (double& a, double& b) const;
    void zoomBy (double factor, double centre = -1.0);
    void zoomFit();
    void clampView();
    juce::TextButton zoomInBtn { "+" }, zoomOutBtn { "-" }, zoomFitBtn { "TODO" }, autoSelBtn { "SELECCION AUTO" };
    void seekTo (float x);
    void seekRiser (float x);
    enum class Drag { None, A, B, New, Seek, SeekRiser, Pan } drag = Drag::None;
    size_t anchor = 0;
    bool moved = false;
    float hoverX = -1.f;
    double panStart = 0.0;
};

// ---- pump / wave shape: live drawing of the curve. Drag = shape (left/right) and depth (up/down), right-click = pick a shape
// where the riser sits between left and right over time (the curve of the pan automation)
class PanView : public juce::Component
{
public:
    explicit PanView (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
private:
    IrkRiserAudioProcessor& proc;
};

class ShapeView : public juce::Component
{
public:
    explicit ShapeView (IrkRiserAudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    std::function<void()> onTouch;
private:
    IrkRiserAudioProcessor& proc;
    float startShape = 0.f, startDepth = 0.f;
    void setParam (const juce::String& id, float plain);
    float getParam (const juce::String& id) const;
};

class HelpDot : public juce::Component
{
public:
    HelpDot (const juce::String& title, const juce::String& body);
    std::function<void (HelpDot*, const juce::String&, const juce::String&)> onOpen;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
private:
    juce::String title, body;
    bool hover = false;
};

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
public:
    void tick() { phase += 0.035f; repaint(); }
private:
    float phase = 0.f;
};

// ---- full-screen cheat sheet (the "?" button)
class HelpOverlay : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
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
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
    void layoutControls();
    void enablePump();
    void applyMode();
    bool stutterMode() const { return proc.apvts.getRawParameterValue (ids::mode)->load() > 0.5f; }
    bool chopType() const { return ! stutterMode() && (int) proc.apvts.getRawParameterValue (ids::type)->load() == (int) irk::Type::ChopRise; }
    bool seqType() const { return ! stutterMode() && (int) proc.apvts.getRawParameterValue (ids::type)->load() >= (int) irk::Type::HypeRepeat; }
    void showHelpFor (juce::Component*);
    void showBubble (HelpDot*, const juce::String&, const juce::String&);

    struct Card { juce::String title; juce::Rectangle<int> r; };
    struct Caption { juce::String text; int x, y, w; };

    IrkRiserAudioProcessor& proc;
    IrkLookAndFeel laf;
    juce::Component content;
    std::vector<Card> cards;
    std::vector<Caption> captions;

    HeaderBar header;
    WaveView wave;
    LiveView live;
    BpmBox bpmBox;
    PresetSelector presetSel;
    DiceButton dice;
    HeartButton heartBtn;
    FavBar favBar;
    Segmented modeSel, monitorSel, listenSeg;
    ArrowSelector typeSel;
    DragButton dragBtn;
    HelpOverlay helpOverlay;
    juce::TextButton captureBtn { "GRABAR" }, previewBtn { "ESCUCHAR" }, clearBtn { "BORRAR" }, helpBtn { "?" };
    juce::ToggleButton loopBtn { "REPETIR" }, hostBtn { "DAW" }, tremBtn { "ON" },
        phaserBtn { "PHASER" }, chorusBtn { "CHORUS" }, echoBtn { "ECHO" }, reverseBtn { "REVERSE" }, accelBtn { "ACELERAR" };
    juce::ComboBox rateBox;
    std::vector<std::unique_ptr<HelpDot>> dots;
    juce::Point<int> secsPos;
    ShapeView shapeView;
    Segmented lengthSeg, waveSel, rateSeg;

    std::unique_ptr<Knob> kSeqDens, kSeqSlices, kSeqGate, kSeqSwing, kSeqAccel, kSeqSeed, kTremShape, kPitch, kCurve, kSweep, kHp, kNoise, kBuild, kDrive, kDriveS, kSize, kTone, kWidth, kTremDepth, kTremAccel,
        kPhaserMix, kChorusMix, kEchoMix, kLowCut, kLevel, kEndFade, kRepeats, kFade, kPan, kRevLevel;
    std::unique_ptr<Knob> kLength, kTremWhen, kFadeIn, kFadeOut, kPanW, kPanS;
    ArrowSelector panSel, chopScaleSel;
    std::unique_ptr<Knob> kChopN, kChopSemis, kChopGlide, kPanSt, kChopShrink, kChopJit, kChopChaos, kChopRat, kChopRest, kChopSlice, kChopZig;
    bool lastChop = false;
    PanView panView;
    juce::TextButton undoBtn { "DESHACER" }, redoBtn { "REHACER" };
    TabStrip tabs;
    int curTab = 0;
    juce::ToggleButton fitBtn { "ENCAJAR AL COMPAS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> aFit;
    void updateVisibility();

    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<BA> aLoop, aHost, aTrem, aPhaser, aChorus, aEcho, aReverse, aAccel;
    std::unique_ptr<CA> aRate;

    uint32_t lastVersion = 0xffffffff;
    bool lastStutter = false, lastSeq = false, firstLayout = true;
    float scale = 1.f;
    juce::uint32 sizeDirtyAt = 0; int sizeDirtyW = 0;     // window size is saved only after it stays put (closing shrinks it)
    void commitSize();
    juce::String helpText;
    static constexpr int W = 900, H = 1074, helpY = 1032;
    std::vector<std::unique_ptr<QuickStyle>> quick;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IrkRiserAudioProcessorEditor)
};
