#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include "dsp/IrkEngine.h"
#include <map>

namespace ids
{
inline const juce::String mode { "mode" }, type { "type" }, length { "length" }, size { "size" }, tone { "tone" },
    width { "width" }, build { "build" }, dryEnd { "dryEnd" }, pitch { "pitch" }, sweep { "sweep" }, noise { "noise" },
    tremOn { "tremOn" }, tremRate { "tremRate" }, tremDepth { "tremDepth" }, tremAccel { "tremAccel" },
    phaserOn { "phaserOn" }, phaserMix { "phaserMix" }, chorusOn { "chorusOn" }, chorusMix { "chorusMix" },
    lowCut { "lowCut" }, level { "level" }, repeats { "repeats" }, rate { "rate" }, fadeIn { "fadeIn" }, pan { "pan" },
    reverse { "reverse" }, accel { "accel" }, revLevel { "revLevel" }, bpmAuto { "bpmAuto" }, bpm { "bpm" },
    monitor { "monitor" }, loop { "loop" }, drive { "drive" }, curve { "curve" }, hpRise { "hpRise" },
    endFade { "endFade" }, echoOn { "echoOn" }, echoMix { "echoMix" }, tremWave { "tremWave" }, tremShape { "tremShape" },
    seqDens { "seqDens" }, seqSlices { "seqSlices" }, seqGate { "seqGate" }, seqSwing { "seqSwing" }, seqAccel { "seqAccel" }, seqSeed { "seqSeed" }, chopN { "chopN" }, chopSemis { "chopSemis" }, chopGlide { "chopGlide" }, chopShrink { "chopShrink" }, chopScale { "chopScale" }, chopJitter { "chopJitter" }, chopChaos { "chopChaos" }, chopRatchet { "chopRatchet" }, chopRests { "chopRests" }, chopSliceVar { "chopSliceVar" }, chopZig { "chopZig" }, listen { "listen" }, fit { "fit" },
    tremWhen { "tremWhen" }, lvFadeIn { "lvFadeIn" }, lvFadeOut { "lvFadeOut" }, panPat { "panPat" }, panWidth { "panWidth" }, panSpeed { "panSpeed" }, outPan { "outPan" };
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

    // ---- favourites (hearts): a snapshot of every sound parameter, kept in a file so it survives sessions and projects
    struct Fav { juce::String name; int base = 0; std::vector<std::pair<juce::String, float>> vals; };
    std::vector<Fav> favs;
    int  favMatch() const;                 // index of the favourite equal to the current sound, or -1
    void toggleFavNow();                   // heart pressed: save the current sound, or remove it if it already is a favourite
    void applyFav (int i);
    void removeFav (int i);
    void stepFav (int delta);
    void loadFavs();
    void saveFavs() const;
    static juce::File favFile();
    std::atomic<juce::uint32> favPopAt { 0 };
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
    // --- listen to the selected piece of the take on its own (no riser)
    void playPiece();
    bool isPiecePlaying() const { return piecePlaying.load(); }
    long long piecePlaySample() const { return piecePlaying.load() ? (long long) (pieceFrom + piecePos.load()) : -1; }
    // --- undo / redo of everything (knobs, presets, selection)
    void beginUndoBurst();
    void undo();
    void redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    bool presetInCats (int idx, const std::vector<juce::String>& cats) const;
    void stepInGroup (const std::vector<juce::String>& cats, int delta);   // quick style boxes: < > inside a family of presets
    double getHostBpm() const { return hostBpm.load(); }
    int getDropBar() const { return dropBar.load(); }
    float getDropBeat() const { return dropBeat.load(); }
    void selectType (int t);                         // choosing a riser type starts from a clean sound
    void resetSelection();                           // back to the word the plugin picked by itself
    void onModeChanged (bool stutter);               // riser <-> stutter: jump to a preset of that mode
    int editorW = 0;                                 // remembered window width (so reopening keeps the size)
    int lastPresetForMode[2] { -1, -1 };
    void toggleExtraWord (size_t sample);           // shift/ctrl-click: keep several words lit
    irk::Pump livePump() const;
    size_t previewSample() const { return previewPos.load(); }
    size_t timelineLength() const { return outLenAtomic.load(); }
    float cursorFraction() const { return cursor.load(); }
    void seekPreview (float fraction);                       // 0..1 over the previewed audio, starts playing if stopped
    bool isPreviewing() const { return previewing.load(); }
    float previewFraction() const;
    bool hasOutput() const;
    bool exportWav (const juce::File& dest) const;
    juce::File makeExportFile() const;
    bool isRendering() const { return renderPending.load() || rendering.load(); }

    // --- UI data
    struct LayerView { size_t start = 0, len = 0, selStart = 0; std::vector<float> envTL, envOwn; };
    struct OutView { size_t len = 0, pre = 0; std::vector<float> tlMin, tlMax; std::vector<LayerView> layers; };
    struct UiSnapshot
    {
        std::vector<float> takeMin, takeMax;
        OutView out;
        std::vector<irk::Seg> extras;
        std::vector<irk::Seg> words;
        size_t takeLen = 0, selA = 0, selB = 0;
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
    void parameterChanged (const juce::String& id, float) override
    {
        // the pump is applied live while playing, so moving its controls never needs a re-render
        noteParam (id);
        if (id == ids::tremOn || id == ids::tremRate || id == ids::tremDepth || id == ids::tremAccel || id == ids::tremWave || id == ids::tremShape
            || id == ids::tremWhen || id == ids::lvFadeIn || id == ids::lvFadeOut || id == ids::panPat || id == ids::panWidth || id == ids::panSpeed || id == ids::outPan) return;
        renderPending = true;
    }
    // ---- undo plumbing
    struct UndoState { std::vector<float> vals; size_t selA = 0, selB = 0; std::vector<irk::Seg> extras; int preset = 0; };
    std::vector<UndoState> undoStack, redoStack;
    std::vector<juce::RangedAudioParameter*> plist;
    std::vector<float> mirror;                       // normalised value of every parameter before the change being made
    std::map<juce::String, int> paramIndex;
    juce::uint32 lastChangeMs = 0;
    bool restoring = false;
    void noteParam (const juce::String& id);
    UndoState captureLive();
    UndoState captureMirror();
    void applyUndoState (const UndoState&);
    void rebuildMirror();
    static bool favParam (const juce::String& id) { return id != ids::bpm && id != ids::bpmAuto && id != ids::monitor && id != ids::loop && id != ids::listen && id != ids::fit; }
    static bool undoable (const juce::String& id) { return id != ids::bpm && id != ids::bpmAuto; }
    // ---- piece playback
    irk::Buf pieceBuf;
    std::atomic<bool> piecePlaying { false };
    std::atomic<size_t> piecePos { 0 };
    size_t pieceFrom = 0;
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
    // position of the take inside the host project (for fitting risers to the bar grid)
    std::atomic<bool> capGetPpq { false };
    double capPpqTmp = -1e9, capBpmTmp = 120.0, capBpbTmp = 4.0;
    std::atomic<double> beat0 { -1e9 }, beatBpm { 120.0 }, beatBpb { 4.0 };
    std::atomic<int> dropBar { -1 };
    std::atomic<float> dropBeat { 1.f };
    std::atomic<bool> autoPreview { false };
    std::atomic<bool> capturing { false }, analysisPending { false }, renderPending { false }, rendering { false };

    // shared data
    mutable juce::CriticalSection dataLock;           // take, words, selection, peaks
    std::shared_ptr<const irk::Buf> take;
    std::vector<irk::Seg> words;
    size_t selA = 0, selB = 0;
    std::vector<float> takeMin, takeMax;
    OutView outView;
    std::vector<irk::Seg> extras;

    mutable juce::CriticalSection outLock;            // rendered audio read by audio thread
    struct Layer { size_t start = 0, len = 0; irk::Buf data; };
    irk::Buf timeBuf;                                 // take (or dry word) the risers are mixed over; may be empty
    std::vector<Layer> layers;                        // risers WITHOUT the pump: the pump is applied live while playing
    std::atomic<size_t> outLenAtomic { 0 };
    irk::Buf expBuf;                                  // primary riser alone, no pump: what gets dragged into the DAW
    float gSm[8] {};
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
