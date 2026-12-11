#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Carga de sonidos
//==============================================================================
juce::File IRKTapProcessor::getInstrumentsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("IRK STUDIOS").getChildFile ("IRK Tap").getChildFile ("Instruments");
}

static void loadUserInstruments (irk::Bank& bank, double hostSR, juce::Thread& thread)
{
    const auto root = IRKTapProcessor::getInstrumentsFolder();
    root.createDirectory();

    const auto readme = root.getChildFile ("LEEME.txt");
    if (! readme.existsAsFile())
        readme.replaceWithText (
            "IRK Tap - tus propios sonidos\r\n"
            "=============================\r\n\r\n"
            "1) Crea una carpeta aqui por cada instrumento (ej. \"Mi Bombo\").\r\n"
            "2) Mete dentro archivos .wav / .aif / .flac (golpes cortos, hasta 4 s).\r\n"
            "3) Pulsa RESCAN en el plugin (o vuelve a abrirlo).\r\n\r\n"
            "Capas de fuerza (suave / media / fuerte):\r\n"
            " - Si el nombre del archivo contiene soft, mid o hard (ej. kick_soft_01.wav),\r\n"
            "   se usa esa capa.\r\n"
            " - Si no, el plugin ordena los archivos por volumen y los reparte solo.\r\n"
            " - Varios archivos en la misma capa = variaciones que rotan (se siente real).\r\n"
            " - Con un solo archivo, la fuerza de tu golpe cambia el volumen.\r\n");

    juce::AudioFormatManager fm;
    fm.registerBasicFormats();

    auto dirs = root.findChildFiles (juce::File::findDirectories, false);
    std::sort (dirs.begin(), dirs.end());

    for (const auto& dir : dirs)
    {
        if (thread.threadShouldExit()) return;

        auto files = dir.findChildFiles (juce::File::findFiles, false);
        std::sort (files.begin(), files.end());

        std::vector<irk::LoadedSample> loaded;
        for (const auto& f : files)
        {
            if (thread.threadShouldExit()) return;
            if (! f.hasFileExtension ("wav;aif;aiff;flac;ogg")) continue;

            std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
            if (r == nullptr || r->lengthInSamples <= 0 || r->numChannels == 0) continue;

            const int n = (int) juce::jmin ((juce::int64) (r->sampleRate * 4.0), r->lengthInSamples);
            juce::AudioBuffer<float> buf ((int) r->numChannels, n);
            if (! r->read (&buf, 0, n, 0, true, true)) continue;

            irk::LoadedSample ls;
            ls.fileName = f.getFileName().toStdString();
            ls.sample.rateScale = r->sampleRate / hostSR;
            ls.sample.data.assign ((size_t) n, 0.0f);
            for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            {
                const float* src = buf.getReadPointer (ch);
                for (int i = 0; i < n; ++i) ls.sample.data[(size_t) i] += src[i] / (float) buf.getNumChannels();
            }

            const int fade = juce::jmin (n, (int) (0.003 * r->sampleRate));
            for (int i = 0; i < fade; ++i) ls.sample.data[(size_t) (n - 1 - i)] *= (float) i / (float) fade;

            const int w = juce::jmin (n, (int) (0.05 * r->sampleRate));
            for (int i = 0; i < w; ++i) ls.loudness = juce::jmax (ls.loudness, std::abs (ls.sample.data[(size_t) i]));

            loaded.push_back (std::move (ls));
        }

        if (! loaded.empty())
            bank.instruments.push_back (irk::buildInstrumentFromSamples (dir.getFileName().toStdString(), std::move (loaded)));
    }
}

void BankLoader::run()
{
    // 1) Sonidos incluidos: el plugin ya suena en cuanto estén listos
    auto synth = std::make_shared<irk::Bank>();
    irk::buildSynthInstruments (*synth, sampleRate);
    if (threadShouldExit()) return;
    owner.installBank (synth);

    // 2) Instrumentos del usuario (carpeta Documents\IRK STUDIOS\IRK Tap\Instruments)
    auto full = std::make_shared<irk::Bank> (*synth);
    loadUserInstruments (*full, sampleRate, *this);
    if (threadShouldExit()) return;
    if (full->instruments.size() > synth->instruments.size())
        owner.installBank (full);
}

//==============================================================================
IRKTapProcessor::IRKTapProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pInput      = apvts.getRawParameterValue ("input");
    pThreshold  = apvts.getRawParameterValue ("threshold");
    pHold       = apvts.getRawParameterValue ("hold");
    pCurve      = apvts.getRawParameterValue ("curve");
    pLeveling   = apvts.getRawParameterValue ("leveling");
    pMix        = apvts.getRawParameterValue ("mix");
    pOutput     = apvts.getRawParameterValue ("output");
    pInstrument = apvts.getRawParameterValue ("instrument");

    for (auto& a : scopePeaks) a.store (0.0f);
    for (auto& a : scopeHits)  a.store (0.0f);
}

IRKTapProcessor::~IRKTapProcessor() { loader.stopThread (10000); }

juce::AudioProcessorValueTreeState::ParameterLayout IRKTapProcessor::createLayout()
{
    using APF = juce::AudioParameterFloat;
    using NR  = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<APF> (juce::ParameterID { "input", 1 },     "Input",     NR (-24.0f, 24.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<APF> (juce::ParameterID { "threshold", 1 }, "Threshold", NR (-60.0f, 0.0f, 0.1f), -30.0f));
    layout.add (std::make_unique<APF> (juce::ParameterID { "hold", 1 },      "Hold",      NR (20.0f, 300.0f, 1.0f, 0.5f), 60.0f));
    layout.add (std::make_unique<APF> (juce::ParameterID { "curve", 1 },     "Curve",     NR (-1.0f, 1.0f, 0.01f), 0.3f));
    layout.add (std::make_unique<APF> (juce::ParameterID { "leveling", 1 },  "Leveling",  NR (0.0f, 1.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<APF> (juce::ParameterID { "mix", 1 },       "Mix",       NR (0.0f, 1.0f, 0.01f), 1.0f));
    layout.add (std::make_unique<APF> (juce::ParameterID { "output", 1 },    "Output",    NR (-24.0f, 12.0f, 0.1f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "instrument", 1 }, "Instrument", 0, 63, 0));
    return layout;
}

void IRKTapProcessor::installBank (std::shared_ptr<irk::Bank> newBank)
{
    juce::StringArray names;
    for (const auto& i : newBank->instruments) names.add (juce::String (i.name));

    std::shared_ptr<irk::Bank> old; // se destruye al salir, fuera del lock y fuera del hilo de audio
    {
        const juce::SpinLock::ScopedLockType sl (bankLock);
        old  = std::move (bank);
        bank = std::move (newBank);
        ++bankGeneration;
    }
    {
        const juce::ScopedLock sl (namesLock);
        instrumentNames = names;
    }
    ++bankVersion;
}

juce::StringArray IRKTapProcessor::getInstrumentNames() const
{
    const juce::ScopedLock sl (namesLock);
    return instrumentNames;
}

void IRKTapProcessor::reloadBank()
{
    loader.stopThread (5000);
    loader.sampleRate = currentSampleRate;
    loader.startThread();
}

void IRKTapProcessor::prepareToPlay (double sampleRate, int)
{
    currentSampleRate = sampleRate;
    detector.prepare (sampleRate);
    engine.prepare (sampleRate);
    engineGeneration = (uint64_t) -1; // fuerza a reenganchar el banco
    scopeStride = juce::jmax (1, (int) (sampleRate * 0.006));
    scopeCounter = 0;
    scopePeakAcc = scopeHitAcc = 0.0f;
    reloadBank();
}

bool IRKTapProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    const auto in  = l.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono()) return false;
    return in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono();
}

void IRKTapProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    // El banco no puede cambiar mientras procesamos este bloque.
    // Si justo se está cambiando, este bloque pasa sin procesar (instante, muy raro).
    const juce::SpinLock::ScopedTryLockType bankGuard (bankLock);
    if (! bankGuard.isLocked()) return;
    if (engineGeneration != bankGeneration)
    {
        engine.setBank (bank.get());
        engineGeneration = bankGeneration;
    }

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n      = buffer.getNumSamples();

    const float inGain  = juce::Decibels::decibelsToGain (pInput->load());
    const float outGain = juce::Decibels::decibelsToGain (pOutput->load());
    const float mix     = pMix->load();
    const int   inst    = (int) pInstrument->load();

    detector.setParams (pThreshold->load(), pHold->load(), pLeveling->load(), pCurve->load());

    for (int i = 0; i < n; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numIn; ++ch) mono += buffer.getReadPointer (ch)[i];
        if (numIn > 0) mono = (mono / (float) numIn) * inGain;

        float vel = 0.0f;
        if (detector.process (mono, vel))
        {
            engine.trigger (inst, vel);
            scopeHitAcc = juce::jmax (scopeHitAcc, vel);
            lastVelocity.store (vel, std::memory_order_relaxed);
            hitCount.fetch_add (1, std::memory_order_relaxed);
        }

        scopePeakAcc = juce::jmax (scopePeakAcc, std::abs (mono));
        if (++scopeCounter >= scopeStride)
        {
            const unsigned w = scopeWrite.load (std::memory_order_relaxed);
            scopePeaks[w & (kScopeSize - 1)].store (scopePeakAcc, std::memory_order_relaxed);
            scopeHits [w & (kScopeSize - 1)].store (scopeHitAcc,  std::memory_order_relaxed);
            scopeWrite.store (w + 1, std::memory_order_release);
            scopeCounter = 0; scopePeakAcc = 0.0f; scopeHitAcc = 0.0f;
        }

        const float wet = engine.render();
        for (int ch = 0; ch < numOut; ++ch)
        {
            auto* d = buffer.getWritePointer (ch);
            const float dry = ch < numIn ? d[i] : 0.0f;
            d[i] = (dry * (1.0f - mix) + wet * mix) * outGain;
        }
    }
}

juce::AudioProcessorEditor* IRKTapProcessor::createEditor() { return new IRKTapEditor (*this); }

void IRKTapProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void IRKTapProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IRKTapProcessor(); }
