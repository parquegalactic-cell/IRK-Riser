#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace irkcolours
{
    const juce::Colour bg      { 0xff070b14 };
    const juce::Colour panel   { 0xff0e1522 };
    const juce::Colour panel2  { 0xff141d2e };
    const juce::Colour accent  { 0xff2f7bff }; // azul IRK
    const juce::Colour glow    { 0xff63c8ff };
    const juce::Colour text    { 0xffb9c6dc };
    const juce::Colour dim     { 0xff5c6b86 };
}

class IRKLookAndFeel : public juce::LookAndFeel_V4
{
public:
    IRKLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

class ScopeView : public juce::Component, private juce::Timer
{
public:
    explicit ScopeView (IRKTapProcessor& p);
    void paint (juce::Graphics&) override;
private:
    void timerCallback() override { repaint(); }
    IRKTapProcessor& proc;
    unsigned lastCount = 0;
    float flash = 0.0f;
};

class IRKTapEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit IRKTapEditor (IRKTapProcessor&);
    ~IRKTapEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    void addKnob (Knob&, const juce::String& name, const juce::String& id, const juce::String& suffix);
    void timerCallback() override;
    void refreshInstruments();

    IRKTapProcessor& proc;
    IRKLookAndFeel laf;
    ScopeView scope;
    Knob kInput, kThreshold, kHold, kCurve, kLeveling, kMix, kOutput;
    juce::ComboBox instrumentBox;
    juce::TextButton folderButton { "FOLDER" }, rescanButton { "RESCAN" };
    std::unique_ptr<juce::ParameterAttachment> instrumentAttach;
    int shownBankVersion = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IRKTapEditor)
};
