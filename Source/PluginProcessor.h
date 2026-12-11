#pragma once
#include <array>
#include <atomic>
#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/HitDetector.h"
#include "Core/TapEngine.h"

class IRKTapProcessor;

// Carga los sonidos (sintetizados + carpetas del usuario) fuera del hilo de audio.
class BankLoader : public juce::Thread
{
public:
    explicit BankLoader (IRKTapProcessor& o) : juce::Thread ("IRK Tap loader"), owner (o) {}
    void run() override;
    double sampleRate = 44100.0;
private:
    IRKTapProcessor& owner;
};

class IRKTapProcessor : public juce::AudioProcessor
{
public:
    IRKTapProcessor();
    ~IRKTapProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "IRK Tap"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Banco de sonidos
    static juce::File getInstrumentsFolder();
    void reloadBank();
    void installBank (std::shared_ptr<irk::Bank> newBank); // lo llama el hilo de carga
    juce::StringArray getInstrumentNames() const;
    int getBankVersion() const { return bankVersion.load(); }

    // Datos para la interfaz (lock-free)
    static constexpr unsigned kScopeSize = 256; // potencia de 2
    std::array<std::atomic<float>, kScopeSize> scopePeaks;
    std::array<std::atomic<float>, kScopeSize> scopeHits;
    std::atomic<unsigned> scopeWrite { 0 };
    std::atomic<float>    lastVelocity { 0.0f };
    std::atomic<unsigned> hitCount { 0 };

private:
    irk::HitDetector detector;
    irk::TapEngine   engine;

    juce::SpinLock bankLock;
    std::shared_ptr<irk::Bank> bank;   // protegido por bankLock
    uint64_t bankGeneration = 0;       // protegido por bankLock
    uint64_t engineGeneration = (uint64_t) -1; // solo hilo de audio

    mutable juce::CriticalSection namesLock;
    juce::StringArray instrumentNames;
    std::atomic<int> bankVersion { 0 };

    BankLoader loader { *this };
    double currentSampleRate = 44100.0;

    std::atomic<float>* pInput = nullptr;
    std::atomic<float>* pThreshold = nullptr;
    std::atomic<float>* pHold = nullptr;
    std::atomic<float>* pCurve = nullptr;
    std::atomic<float>* pLeveling = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pInstrument = nullptr;

    int scopeStride = 256, scopeCounter = 0;
    float scopePeakAcc = 0.0f, scopeHitAcc = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IRKTapProcessor)
};
