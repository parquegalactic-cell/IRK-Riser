#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include "dsp/IrkEngine.h"

namespace ids
{
inline const juce::String mode { "mode" }, type { "type" }, length { "length" }, size { "size" }, tone { "tone" },
    width { "width" }, build { "build" }, dryEnd { "dryEnd" }, pitch { "pitch" }, sweep { "sweep" }, noise { "noise" },
    tremOn { "tremOn" }, tremRate { "tremRate" }, tremDepth { "tremDepth" }, tremAccel { "tremAccel" },
    phaserOn { "phaserOn" }, phaserMix { "phaserMix" }, chorusOn { "chorusOn" }, chorusMix { "chorusMix" },
    lowCut { "lowCut" }, level { "level" }, repeats { "repeats" }, rate { "rate" }, fadeIn { "fadeIn" }, pan { "pan" },
    reverse { "reverse" }, accel { "accel" }, revLevel { "revLevel" }, bpmAuto { "bpmAuto" }, bpm { "bpm" },
    monitor { "monitor" }, loop { "loop" }, drive { "drive" }, curve { "curve" }, hpRise { "hpRise" },
    endFade { "endFade" }, echoOn { "echoOn" }, echoMix { "echoMix" }, tremWave { "tremWave" }, tremShape { "tremShape" };
}

class IrkRiserAudioProcessor : public juce::AudioProcessor,
                               private juce::AudioProcessorValueTreeState::Listener
{
public:
    IrkRiserAudioProcessor();
    ~IrkRiserAudioProcessor() override;

    // --- AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "IRK Riser"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int i) override { applyPreset (i); }
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- presets
    void applyPreset (int index);
    void stepPreset (int delta);
    void randomize();
    int currentPreset = 0;

    // --- capture / take
    void startCapture();
    void stopCapture();
    bool isCapturing() const { return capturing.load(); }
    float captureSeconds() const { return (float) ((double) capPos.load() / std::max (1.0, sr)); }
    void loadAudioFile (const juce::File& f);
    void clearTake();

    // --- selection
    void setSelection (size_t a, size_t b);

    // --- preview / export
    void startPreview();
    void stopPreview() { previewing = false; }
    void togglePlay();
    float cursorFraction() const { return cursor.load(); }
    void seekPreview (float fraction);                       // 0..1 over the previewed audio, starts playing if stopped
    bool isPreviewing() const { return previewing.load(); }
    float previewFraction() const;
    bool hasOutput() const;
    bool exportWav (const juce::File& dest) const;
    juce::File makeExportFile() const;
    bool isRendering() const { return renderPending.load() || rendering.load(); }

    // --- UI data
    struct UiSnapshot
    {
        std::vector<float> takeMin, takeMax, outMin, outMax;
        std::vector<irk::Seg> words;
        size_t takeLen = 0, outLen = 0, selA = 0, selB = 0;
        float selFrac = -1.f, riserFrac = -1.f;
        double sr = 44100.0;
        bool hasTake = false;
    };
    UiSnapshot getUi() const;
    std::atomic<uint32_t> uiVersion { 0 };
    double effectiveBpm() const { return effBpm.load(); }
    double sampleRate() const { return sr; }
    void readScope (float* dst, int n) const;                // last n output samples (mono) for the live visuals
    float levelL() const { return lvlL.load(); }
    float levelR() const { return lvlR.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    static const double lengthBeatsTable[10];
    static const double rateBeatsTable[7];

private:
    void parameterChanged (const juce::String&, float) override { renderPending = true; }
    irk::Params buildParams() const;
    float getf (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    void setTake (irk::Buf&& b);
    void resampleTakeTo (double newSr);

    // render worker
    class Worker : public juce::Thread
    {
    public:
        explicit Worker (IrkRiserAudioProcessor& o) : juce::Thread ("IRK Riser render"), owner (o) {}
        void run() override { owner.workerLoop(); }
    private:
        IrkRiserAudioProcessor& owner;
    };
    void workerLoop();
    void doAnalyze();
    void doRender();
    void computeOutPeaks();

    Worker worker { *this };

    double sr = 44100.0;
    double takeSr = 44100.0;

    // capture buffers (audio thread writes, worker reads once capturing==false)
    std::vector<float> capL, capR;
    std::atomic<size_t> capPos { 0 };
    std::atomic<bool> autoPreview { false };
    std::atomic<bool> capturing { false }, analysisPending { false }, renderPending { false }, rendering { false };

    // shared data
    mutable juce::CriticalSection dataLock;           // take, words, selection, peaks
    std::shared_ptr<const irk::Buf> take;
    std::vector<irk::Seg> words;
    size_t selA = 0, selB = 0;
    std::vector<float> takeMin, takeMax, outMinV, outMaxV;

    mutable juce::CriticalSection outLock;            // rendered audio read by audio thread
    irk::Buf outBuf, baBuf;
    std::atomic<size_t> outLenAtomic { 0 }, baLenAtomic { 0 }, selStartAtomic { 0 }, riserStartAtomic { 0 };
    irk::Buf expBuf;                                  // riser only: what gets dragged into the DAW
    std::atomic<float> cursor { 0.f };                // where playback starts (click / space)
    std::atomic<bool> cursorUser { false };
    static constexpr int kScope = 8192;
    float scopeBuf[kScope] {};
    std::atomic<int> scopeWrite { 0 };
    std::atomic<float> lvlL { 0.f }, lvlR { 0.f };
    void resetSoundParams();

    std::atomic<bool> previewing { false };
    std::atomic<size_t> previewPos { 0 };
    std::atomic<double> effBpm { 120.0 }, hostBpm { 0.0 };
    std::atomic<int> monitorMode { 0 };
    mutable std::atomic<int> exportCounter { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IrkRiserAudioProcessor)
};
