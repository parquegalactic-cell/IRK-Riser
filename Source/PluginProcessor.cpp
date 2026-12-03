#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

const double IrkRiserAudioProcessor::lengthBeatsTable[10] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 };
const double IrkRiserAudioProcessor::rateBeatsTable[7] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625 };

static constexpr int kPeakCols = 1000;

static void peaksOf (const irk::Buf& b, std::vector<float>& mn, std::vector<float>& mx)
{
    mn.assign (kPeakCols, 0.f); mx.assign (kPeakCols, 0.f);
    const size_t n = b.size();
    if (n == 0) return;
    for (int c = 0; c < kPeakCols; ++c)
    {
        const size_t a = (size_t) ((double) n * c / kPeakCols), e = std::max (a + 1, (size_t) ((double) n * (c + 1) / kPeakCols));
        float lo = 0.f, hi = 0.f;
        for (size_t i = a; i < e && i < n; ++i)
        {
            const float m = 0.5f * (b.l[i] + b.r[i]);
            lo = std::min (lo, m); hi = std::max (hi, m);
        }
        mn[(size_t) c] = lo; mx[(size_t) c] = hi;
    }
}

// ------------------------------------------------------------------------------------------------
juce::AudioProcessorValueTreeState::ParameterLayout IrkRiserAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    using Choice = juce::AudioParameterChoice;
    using Float = juce::AudioParameterFloat;
    using Bool = juce::AudioParameterBool;
    using Int = juce::AudioParameterInt;
    using R = juce::NormalisableRange<float>;
    auto pid = [] (const juce::String& s) { return juce::ParameterID { s, 1 }; };
    auto pct = [&] (const juce::String& id, const juce::String& name, float def, float hi = 1.f)
    { layout.add (std::make_unique<Float> (pid (id), name, R (0.f, hi, 0.001f), def)); };

    layout.add (std::make_unique<Choice> (pid (ids::mode), "Mode", juce::StringArray { "Riser", "Stutters" }, 0));
    layout.add (std::make_unique<Choice> (pid (ids::type), "Riser Type",
                                          juce::StringArray { "Clean Reverse", "Shimmer Wash", "Stutter Build", "Granular Swell", "Gated Pulse", "Tape Rise" }, 0));
    layout.add (std::make_unique<Choice> (pid (ids::length), "Length",
                                          juce::StringArray { "1 beat", "2 beats", "3 beats", "1 bar", "1.5 bars", "2 bars", "3 bars", "4 bars", "6 bars", "8 bars" }, 5));
    pct (ids::size, "Size", 0.7f);
    pct (ids::tone, "Tone", 0.6f);
    pct (ids::width, "Width", 1.f, 2.f);
    pct (ids::build, "Build", 0.5f);
    layout.add (std::make_unique<Bool> (pid (ids::dryEnd), "Take After Riser", true));
    layout.add (std::make_unique<Float> (pid (ids::pitch), "Pitch Rise", R (0.f, 24.f, 0.1f), 0.f));
    layout.add (std::make_unique<Float> (pid (ids::curve), "Pitch Curve", R (0.f, 1.f, 0.001f), 0.5f));
    pct (ids::sweep, "Filter Sweep", 0.f);
    pct (ids::hpRise, "High-Pass Rise", 0.f);
    pct (ids::drive, "Drive", 0.f);
    pct (ids::noise, "Noise", 0.f);

    layout.add (std::make_unique<Bool> (pid (ids::tremOn), "Tremolo On", false));
    const juce::StringArray rates { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/64" };
    layout.add (std::make_unique<Choice> (pid (ids::tremRate), "Tremolo Rate", rates, 3));
    pct (ids::tremDepth, "Tremolo Depth", 0.5f);
    pct (ids::tremAccel, "Tremolo Accel", 0.f);

    layout.add (std::make_unique<Bool> (pid (ids::phaserOn), "Phaser On", false));
    pct (ids::phaserMix, "Phaser Mix", 0.5f);
    layout.add (std::make_unique<Bool> (pid (ids::chorusOn), "Chorus On", false));
    pct (ids::chorusMix, "Chorus Mix", 0.5f);

    layout.add (std::make_unique<Bool> (pid (ids::echoOn), "Echo On", false));
    pct (ids::echoMix, "Echo Mix", 0.4f);
    pct (ids::endFade, "End Fade", 0.f);
    layout.add (std::make_unique<Float> (pid (ids::lowCut), "Low Cut", R (20.f, 500.f, 1.f, 0.4f), 20.f));
    layout.add (std::make_unique<Float> (pid (ids::level), "Level", R (-24.f, 12.f, 0.1f), 0.f));

    layout.add (std::make_unique<Int> (pid (ids::repeats), "Repeats", 1, 32, 8));
    layout.add (std::make_unique<Choice> (pid (ids::rate), "Stutter Rate", rates, 3));
    pct (ids::fadeIn, "Fade In", 0.5f);
    pct (ids::pan, "Pan", 0.5f);
    layout.add (std::make_unique<Bool> (pid (ids::reverse), "Reverse", false));
    layout.add (std::make_unique<Bool> (pid (ids::accel), "Accelerate (x2)", false));
    pct (ids::revLevel, "Reverb Level", 0.3f);

    layout.add (std::make_unique<Bool> (pid (ids::bpmAuto), "BPM Auto (Host)", true));
    layout.add (std::make_unique<Float> (pid (ids::bpm), "BPM", R (30.f, 300.f, 0.01f), 120.f));
    layout.add (std::make_unique<Choice> (pid (ids::monitor), "Monitor", juce::StringArray { "Vox Only", "With Beat", "Before / After" }, 1));
    layout.add (std::make_unique<Bool> (pid (ids::loop), "Loop Preview", false));
    return layout;
}

IrkRiserAudioProcessor::IrkRiserAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "IRK_RISER", createLayout())
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            apvts.addParameterListener (rp->paramID, this);
    worker.startThread();
}

IrkRiserAudioProcessor::~IrkRiserAudioProcessor()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            apvts.removeParameterListener (rp->paramID, this);
    worker.stopThread (4000);
}

bool IrkRiserAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void IrkRiserAudioProcessor::prepareToPlay (double sampleRate, int)
{
    const bool changed = std::abs (sampleRate - sr) > 1.0;
    sr = sampleRate;
    const size_t cap = (size_t) (30.0 * sr);
    if (capL.size() != cap) { capL.assign (cap, 0.f); capR.assign (cap, 0.f); }
    if (changed) resampleTakeTo (sr);
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) hostBpm = *b;
    {
        const bool autoB = getf (ids::bpmAuto) > 0.5f;
        const double hb = hostBpm.load();
        const double eb = (autoB && hb > 20.0) ? hb : (double) getf (ids::bpm);
        if (std::abs (eb - effBpm.load()) > 0.01) { effBpm = eb; renderPending = true; }
    }

    // ---- capture the incoming audio (host keeps passing through)
    if (capturing.load())
    {
        size_t pos = capPos.load();
        const float* inL = buffer.getReadPointer (0);
        const float* inR = buffer.getReadPointer (nch > 1 ? 1 : 0);
        for (int i = 0; i < n; ++i)
        {
            if (pos >= capL.size()) { capturing = false; analysisPending = true; break; }
            capL[pos] = inL[i]; capR[pos] = inR[i]; ++pos;
        }
        capPos = pos;
    }

    // ---- preview of the generated riser
    if (previewing.load())
    {
        const int mm = (int) getf (ids::monitor);
        const bool loopOn = getf (ids::loop) > 0.5f;
        const juce::ScopedTryLock tl (outLock);
        if (tl.isLocked())
        {
            const irk::Buf& pb = (mm == 2 && ! baBuf.empty()) ? baBuf : outBuf;
            if (pb.empty()) previewing = false;
            else
            {
                if (mm != 1) buffer.clear();
                size_t pos = previewPos.load();
                float* oL = buffer.getWritePointer (0);
                float* oR = buffer.getWritePointer (nch > 1 ? 1 : 0);
                for (int i = 0; i < n; ++i)
                {
                    if (pos >= pb.size())
                    {
                        if (loopOn) pos = 0; else { previewing = false; break; }
                    }
                    oL[i] += pb.l[pos];
                    if (nch > 1) oR[i] += pb.r[pos];
                    ++pos;
                }
                previewPos = pos;
            }
        }
    }

    // ---- live visual feed (what the user hears at the output)
    {
        const float* oL = buffer.getReadPointer (0);
        const float* oR = buffer.getReadPointer (nch > 1 ? 1 : 0);
        int w = scopeWrite.load();
        float pl = 0.f, pr = 0.f;
        for (int i = 0; i < n; ++i)
        {
            pl = std::max (pl, std::abs (oL[i])); pr = std::max (pr, std::abs (oR[i]));
            scopeBuf[w] = 0.5f * (oL[i] + oR[i]);
            w = (w + 1) & (kScope - 1);
        }
        scopeWrite = w;
        lvlL = pl; lvlR = pr;
    }
}

void IrkRiserAudioProcessor::readScope (float* dst, int n) const
{
    int w = scopeWrite.load();
    for (int i = n - 1; i >= 0; --i) { w = (w - 1) & (kScope - 1); dst[i] = scopeBuf[w]; }
}

void IrkRiserAudioProcessor::seekPreview (float f)
{
    const int mm = (int) getf (ids::monitor);
    const size_t len = (mm == 2 && baLenAtomic.load() > 0) ? baLenAtomic.load() : outLenAtomic.load();
    if (len == 0) return;
    previewPos = (size_t) ((double) juce::jlimit (0.f, 0.999f, f) * (double) len);
    previewing = true;
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::startCapture()
{
    previewing = false;
    capPos = 0;
    capturing = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::stopCapture()
{
    if (! capturing.exchange (false)) return;
    analysisPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::clearTake()
{
    previewing = false;
    {
        juce::ScopedLock sl (dataLock);
        take.reset(); words.clear(); selA = selB = 0; takeMin.clear(); takeMax.clear();
        outMinV.clear(); outMaxV.clear();
    }
    {
        juce::ScopedLock sl (outLock);
        outBuf.clear(); baBuf.clear(); outLenAtomic = 0; baLenAtomic = 0;
    }
    uiVersion++;
}

void IrkRiserAudioProcessor::setTake (irk::Buf&& b)
{
    auto words2 = irk::detectWords (b, sr);
    const auto sel = irk::pickDefaultWord (b, words2, sr);
    std::vector<float> mn, mx;
    peaksOf (b, mn, mx);
    {
        juce::ScopedLock sl (dataLock);
        take = std::make_shared<const irk::Buf> (std::move (b));
        words = std::move (words2);
        selA = sel.a; selB = sel.b;
        takeMin = std::move (mn); takeMax = std::move (mx);
        takeSr = sr;
    }
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::resampleTakeTo (double newSr)
{
    std::shared_ptr<const irk::Buf> t;
    double old;
    {
        juce::ScopedLock sl (dataLock);
        t = take; old = takeSr;
    }
    if (! t || std::abs (old - newSr) < 1.0) { takeSr = newSr; return; }
    const double rate = old / newSr;           // read step in the old buffer per new sample
    irk::Buf nb = irk::detail::resampleConst (*t, rate);
    const double ratio = newSr / old;
    {
        juce::ScopedLock sl (dataLock);
        selA = (size_t) ((double) selA * ratio); selB = std::min (nb.size(), (size_t) ((double) selB * ratio));
        for (auto& w : words) { w.a = (size_t) ((double) w.a * ratio); w.b = std::min (nb.size(), (size_t) ((double) w.b * ratio)); }
        peaksOf (nb, takeMin, takeMax);
        take = std::make_shared<const irk::Buf> (std::move (nb));
        takeSr = newSr;
    }
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::loadAudioFile (const juce::File& f)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
    if (rd == nullptr || rd->lengthInSamples < 256) return;
    const int num = (int) std::min<juce::int64> (rd->lengthInSamples, (juce::int64) (30.0 * rd->sampleRate));
    juce::AudioBuffer<float> ab ((int) std::max<unsigned> (2u, rd->numChannels), num);
    ab.clear();
    rd->read (&ab, 0, num, 0, true, true);
    if (rd->numChannels == 1) ab.copyFrom (1, 0, ab, 0, 0, num);
    irk::Buf b; b.resize ((size_t) num);
    std::copy (ab.getReadPointer (0), ab.getReadPointer (0) + num, b.l.begin());
    std::copy (ab.getReadPointer (1), ab.getReadPointer (1) + num, b.r.begin());
    if (std::abs (rd->sampleRate - sr) > 1.0) b = irk::detail::resampleConst (b, rd->sampleRate / sr);
    previewing = false;
    autoPreview = true;
    setTake (std::move (b));
}

void IrkRiserAudioProcessor::setSelection (size_t a, size_t b)
{
    {
        juce::ScopedLock sl (dataLock);
        if (! take) return;
        if (a > b) std::swap (a, b);
        b = std::min (b, take->size());
        if (b <= a + 64) return;
        selA = a; selB = b;
    }
    renderPending = true;
    uiVersion++;
}

// ------------------------------------------------------------------------------------------------
irk::Params IrkRiserAudioProcessor::buildParams() const
{
    irk::Params p;
    p.mode = getf (ids::mode) > 0.5f ? irk::Mode::Stutter : irk::Mode::Riser;
    p.type = (irk::Type) juce::jlimit (0, 5, (int) getf (ids::type));
    p.bpm = std::max (20.0, effBpm.load());
    p.lengthBeats = lengthBeatsTable[juce::jlimit (0, 9, (int) getf (ids::length))];
    p.size = getf (ids::size); p.tone = getf (ids::tone); p.width = getf (ids::width); p.build = getf (ids::build);
    p.dryAtEnd = getf (ids::dryEnd) > 0.5f;
    p.pitchCurve = getf (ids::curve); p.hpRise = getf (ids::hpRise); p.drive = getf (ids::drive);
    p.endFade = getf (ids::endFade); p.echoOn = getf (ids::echoOn) > 0.5f; p.echoMix = getf (ids::echoMix);
    p.pitchRise = getf (ids::pitch); p.sweep = getf (ids::sweep); p.noise = getf (ids::noise);
    p.tremOn = getf (ids::tremOn) > 0.5f;
    p.tremRateBeats = rateBeatsTable[juce::jlimit (0, 6, (int) getf (ids::tremRate))];
    p.tremDepth = getf (ids::tremDepth); p.tremAccel = getf (ids::tremAccel);
    p.phaserOn = getf (ids::phaserOn) > 0.5f; p.phaserMix = getf (ids::phaserMix);
    p.chorusOn = getf (ids::chorusOn) > 0.5f; p.chorusMix = getf (ids::chorusMix);
    p.lowCutHz = getf (ids::lowCut); p.levelDb = getf (ids::level);
    p.repeats = (int) getf (ids::repeats);
    p.rateBeats = rateBeatsTable[juce::jlimit (0, 6, (int) getf (ids::rate))];
    p.fadeIn = getf (ids::fadeIn); p.pan = getf (ids::pan);
    p.reverse = getf (ids::reverse) > 0.5f; p.accel = getf (ids::accel) > 0.5f;
    p.reverbLevel = getf (ids::revLevel);
    return p;
}

void IrkRiserAudioProcessor::workerLoop()
{
    while (! worker.threadShouldExit())
    {
        worker.wait (30);
        if (worker.threadShouldExit()) break;

        if (analysisPending.exchange (false)) doAnalyze();

        if (renderPending.exchange (false))
        {
            rendering = true;
            juce::Thread::sleep (45);                      // debounce knob movements
            if (renderPending.load()) continue;           // newer change arrived, handle it next loop
            doRender();
            rendering = false;
        }
    }
}

void IrkRiserAudioProcessor::doAnalyze()
{
    const size_t len = std::min (capPos.load(), capL.size());
    if (len < (size_t) (0.05 * sr)) return;
    autoPreview = true;
    irk::Buf b; b.resize (len);
    std::copy (capL.begin(), capL.begin() + (long) len, b.l.begin());
    std::copy (capR.begin(), capR.begin() + (long) len, b.r.begin());
    setTake (std::move (b));
}

void IrkRiserAudioProcessor::doRender()
{
    std::shared_ptr<const irk::Buf> t;
    size_t a, b;
    {
        juce::ScopedLock sl (dataLock);
        t = take; a = selA; b = selB;
    }
    if (! t) return;
    const irk::Params p = buildParams();
    irk::RenderInfo ri;
    irk::Buf o = irk::render (*t, a, b, p, takeSr, &ri);

    irk::Buf ba;
    if (! o.empty() && ri.takeLen == 0)
    {
        irk::Buf dry = irk::slice (*t, a, b);
        const float pk = irk::detail::peakOf (dry);
        if (pk > 1e-6f) for (size_t i = 0; i < dry.size(); ++i) { dry.l[i] *= 0.89f / pk; dry.r[i] *= 0.89f / pk; }
        irk::detail::fadeEdges (dry, 96, 192);
        const size_t gap = (size_t) (0.35 * takeSr);
        ba.resize (dry.size() + gap + o.size());
        irk::detail::addInto (ba, dry, 0);
        irk::detail::addInto (ba, o, dry.size() + gap);
    }
    std::vector<float> mn, mx;
    peaksOf (o, mn, mx);
    {
        juce::ScopedLock sl (outLock);
        outBuf.l.swap (o.l); outBuf.r.swap (o.r);
        baBuf.l.swap (ba.l); baBuf.r.swap (ba.r);
        takeStartAtomic = ri.takeLen > 0 ? ri.takeStart : 0;
        outLenAtomic = outBuf.size(); baLenAtomic = baBuf.size();
        if (previewPos.load() >= std::max (outBuf.size(), baBuf.size())) previewPos = 0;
        if (outLenAtomic.load() > 0 && autoPreview.exchange (false)) { previewPos = 0; previewing = true; }
    }
    {
        juce::ScopedLock sl (dataLock);
        outMinV = std::move (mn); outMaxV = std::move (mx);
    }
    uiVersion++;
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::startPreview()
{
    if (! hasOutput()) return;
    previewPos = 0;
    previewing = true;
}

float IrkRiserAudioProcessor::previewFraction() const
{
    const juce::ScopedTryLock tl (outLock);
    if (! tl.isLocked()) return -1.f;
    const int mm = (int) getf (ids::monitor);
    const size_t len = (mm == 2 && ! baBuf.empty()) ? baBuf.size() : outBuf.size();
    if (len == 0 || ! previewing.load()) return -1.f;
    return (float) ((double) previewPos.load() / (double) len);
}

bool IrkRiserAudioProcessor::hasOutput() const { return outLenAtomic.load() > 0; }

juce::File IrkRiserAudioProcessor::makeExportFile() const
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("IRK Riser");
    dir.createDirectory();
    const bool st = getf (ids::mode) > 0.5f;
    const juce::String nm = st ? juce::String ("Stutter") : juce::String (irk::typeName ((int) getf (ids::type))).toLowerCase().replaceCharacter (' ', '_');
    const int idx = (exportCounter++) % 40;
    return dir.getChildFile ("IRK_" + nm + "_" + juce::String (juce::roundToInt (effBpm.load())) + "bpm_" + juce::String (idx + 1) + ".wav");
}

bool IrkRiserAudioProcessor::exportWav (const juce::File& dest) const
{
    irk::Buf copy;
    {
        const juce::ScopedLock sl (outLock);
        copy = outBuf;
        const size_t ts = takeStartAtomic.load();
        if (ts > 0 && ts < copy.size()) { copy.l.resize (ts); copy.r.resize (ts); }   // export the riser only: the vocal is already in the DAW
    }
    if (copy.empty()) return false;
    dest.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::FileOutputStream> fos (dest.createOutputStream());
    if (fos == nullptr) return false;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (fos.get(), takeSr, 2, 24, {}, 0));
    if (w == nullptr) return false;
    fos.release();
    juce::AudioBuffer<float> ab (2, (int) copy.size());
    std::copy (copy.l.begin(), copy.l.end(), ab.getWritePointer (0));
    std::copy (copy.r.begin(), copy.r.end(), ab.getWritePointer (1));
    return w->writeFromAudioSampleBuffer (ab, 0, ab.getNumSamples());
}

IrkRiserAudioProcessor::UiSnapshot IrkRiserAudioProcessor::getUi() const
{
    UiSnapshot s;
    {
        const juce::ScopedLock sl (dataLock);
        s.takeMin = takeMin; s.takeMax = takeMax; s.outMin = outMinV; s.outMax = outMaxV;
        s.words = words; s.selA = selA; s.selB = selB; s.sr = takeSr;
        s.hasTake = take != nullptr; s.takeLen = take ? take->size() : 0;
    }
    s.outLen = outLenAtomic.load();
    s.takeFrac = (s.outLen > 0 && takeStartAtomic.load() > 0) ? (float) ((double) takeStartAtomic.load() / (double) s.outLen) : -1.f;
    return s;
}

// ------------------------------------------------------------------------------------------------
int IrkRiserAudioProcessor::getNumPrograms() { return (int) irkPresets().size(); }
const juce::String IrkRiserAudioProcessor::getProgramName (int i)
{
    const auto& p = irkPresets();
    return (i >= 0 && i < (int) p.size()) ? juce::String (p[(size_t) i].name) : juce::String();
}

void IrkRiserAudioProcessor::resetSoundParams()
{
    // defaults for everything that is part of a "sound" (BPM / monitor / loop are left alone)
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto& id = rp->paramID;
            if (id == ids::bpm || id == ids::bpmAuto || id == ids::monitor || id == ids::loop) continue;
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
}

void IrkRiserAudioProcessor::applyPreset (int index)
{
    const auto& list = irkPresets();
    if (list.empty()) return;
    index = juce::jlimit (0, (int) list.size() - 1, index);
    resetSoundParams();
    for (auto& kv : list[(size_t) index].values)
        if (auto* rp = apvts.getParameter (kv.first))
        {
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second));
            rp->endChangeGesture();
        }
    currentPreset = index;
    autoPreview = true;               // hear every preset immediately: fast A/B-ing
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::randomize()
{
    juce::Random r;
    auto setV = [&] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
    };
    auto rnd = [&] (float a, float b) { return a + (b - a) * r.nextFloat(); };
    auto chance = [&] (float c) { return r.nextFloat() < c; };
    const bool st = getf (ids::mode) > 0.5f;
    const float modeKeep = getf (ids::mode);
    resetSoundParams();
    setV ("mode", modeKeep);
    setV ("size", rnd (0.25f, 1.f)); setV ("tone", rnd (0.15f, 0.95f)); setV ("width", rnd (0.7f, 1.9f));
    if (st)
    {
        setV ("repeats", (float) (4 + r.nextInt (17))); setV ("rate", (float) (1 + r.nextInt (6)));
        setV ("fadeIn", rnd (0.f, 1.f)); setV ("pan", rnd (0.2f, 1.f));
        setV ("reverse", chance (0.3f) ? 1.f : 0.f); setV ("accel", chance (0.35f) ? 1.f : 0.f);
        setV ("revLevel", rnd (0.1f, 0.6f));
    }
    else
    {
        const int t = r.nextInt (6);
        setV ("type", (float) t); setV ("length", (float) (3 + r.nextInt (7)));
        setV ("build", rnd (0.2f, 0.95f));
        if (chance (0.4f)) { setV ("pitch", rnd (3.f, 19.f)); setV ("curve", rnd (0.2f, 0.9f)); }
        setV ("sweep", chance (0.6f) ? rnd (0.1f, 0.8f) : 0.f);
        if (chance (0.35f)) setV ("hpRise", rnd (0.2f, 0.7f));
        if (chance (0.25f)) setV ("noise", rnd (0.1f, 0.5f));
        if (chance (0.15f) || t == 4) { setV ("tremOn", 1.f); setV ("tremRate", (float) r.nextInt (6)); setV ("tremDepth", rnd (0.5f, 1.f)); setV ("tremAccel", rnd (0.f, 0.8f)); }
        if (chance (0.2f)) setV ("dryEnd", 0.f);
        if (chance (0.25f)) setV ("endFade", rnd (0.1f, 0.6f));
    }
    if (chance (0.2f)) { setV ("phaserOn", 1.f); setV ("phaserMix", rnd (0.3f, 0.8f)); }
    if (chance (0.25f)) { setV ("chorusOn", 1.f); setV ("chorusMix", rnd (0.25f, 0.7f)); }
    if (chance (0.2f)) { setV ("echoOn", 1.f); setV ("echoMix", rnd (0.25f, 0.6f)); }
    if (chance (0.2f)) setV ("drive", rnd (0.1f, 0.6f));
    autoPreview = true;
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::stepPreset (int delta)
{
    const int n = (int) irkPresets().size();
    applyPreset ((currentPreset + delta + n) % n);
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);

    std::shared_ptr<const irk::Buf> t;
    size_t a, b, start = 0;
    {
        juce::ScopedLock sl (dataLock);
        t = take; a = selA; b = selB;
        if (! words.empty()) { const size_t pre = (size_t) (0.1 * takeSr); start = words.front().a > pre ? words.front().a - pre : 0; }
    }
    if (t && t->size() > 256)
    {
        if (a < start) start = 0;
        const size_t end = std::min (t->size(), start + (size_t) (20.0 * takeSr));
        juce::MemoryBlock pcm ((end - start) * 2 * sizeof (juce::int16));
        auto* d = static_cast<juce::int16*> (pcm.getData());
        for (size_t i = start; i < end; ++i)
        {
            d[(i - start) * 2]     = (juce::int16) juce::roundToInt (juce::jlimit (-1.f, 1.f, t->l[i]) * 32767.f);
            d[(i - start) * 2 + 1] = (juce::int16) juce::roundToInt (juce::jlimit (-1.f, 1.f, t->r[i]) * 32767.f);
        }
        juce::ValueTree tv ("TAKE");
        tv.setProperty ("sr", takeSr, nullptr);
        tv.setProperty ("selA", (juce::int64) (a - start), nullptr);
        tv.setProperty ("selB", (juce::int64) (std::min (b, end) - start), nullptr);
        tv.setProperty ("pcm", juce::var (pcm), nullptr);
        state.addChild (tv, -1, nullptr);
    }
    juce::MemoryOutputStream mos (dest, false);
    state.writeToStream (mos);
}

void IrkRiserAudioProcessor::setStateInformation (const void* data, int size)
{
    auto vt = juce::ValueTree::readFromData (data, (size_t) size);
    if (! vt.isValid()) return;
    auto tv = vt.getChildWithName ("TAKE");
    irk::Buf nb;
    size_t a = 0, b = 0;
    double bufSr = sr;
    if (tv.isValid())
    {
        if (auto* mb = tv.getProperty ("pcm").getBinaryData())
        {
            const size_t frames = mb->getSize() / (2 * sizeof (juce::int16));
            const auto* d = static_cast<const juce::int16*> (mb->getData());
            nb.resize (frames);
            for (size_t i = 0; i < frames; ++i) { nb.l[i] = d[i * 2] / 32767.f; nb.r[i] = d[i * 2 + 1] / 32767.f; }
            bufSr = (double) tv.getProperty ("sr", sr);
            a = (size_t) (juce::int64) tv.getProperty ("selA", 0);
            b = (size_t) (juce::int64) tv.getProperty ("selB", 0);
        }
        vt.removeChild (tv, nullptr);
    }
    currentPreset = (int) vt.getProperty ("preset", 0);
    apvts.replaceState (vt);

    if (! nb.empty())
    {
        if (std::abs (bufSr - sr) > 1.0)
        {
            const double ratio = sr / bufSr;
            nb = irk::detail::resampleConst (nb, bufSr / sr);
            a = (size_t) ((double) a * ratio); b = (size_t) ((double) b * ratio);
        }
        setTake (std::move (nb));
        if (b > a) setSelection (a, b);
    }
    renderPending = true;
}

juce::AudioProcessorEditor* IrkRiserAudioProcessor::createEditor() { return new IrkRiserAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IrkRiserAudioProcessor(); }
