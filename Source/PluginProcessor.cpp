#include "PluginProcessor.h"
#include "Utf8.h"
#include "PluginEditor.h"
#include "Presets.h"

const double IrkRiserAudioProcessor::lengthBeatsTable[10] = { 1, 2, 3, 4, 6, 8, 12, 16, 24, 32 };
const double IrkRiserAudioProcessor::rateBeatsTable[7] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 0.0625 };

static constexpr int kPeakCols = 1000;

static void peaksOf (const irk::Buf& b, std::vector<float>& mn, std::vector<float>& mx, int kPeakCols = ::kPeakCols)
{
    mn.assign ((size_t) kPeakCols, 0.f); mx.assign ((size_t) kPeakCols, 0.f);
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
                                          [] { juce::StringArray a; for (int i = 0; i < (int) irk::Type::Count; ++i) a.add (irk::typeName (i)); return a; }(), 0));
    layout.add (std::make_unique<Choice> (pid (ids::length), "Length",
                                          SA ({ "1 tiempo", "2 tiempos", "3 tiempos", U8 ("1 compás"), "1.5 compases", "2 compases", "3 compases", "4 compases", "6 compases", "8 compases" }), 3));
    pct (ids::size, "Size", 0.7f);
    pct (ids::tone, "Tone", 0.6f);
    pct (ids::width, "Width", 1.f, 2.f);
    pct (ids::build, "Build", 0.5f);
    layout.add (std::make_unique<Bool> (pid (ids::dryEnd), "With Take", true));
    layout.add (std::make_unique<Bool> (pid (ids::fit), "Fit To Bar", true));
    layout.add (std::make_unique<Choice> (pid (ids::listen), "Listen", SA ({ "Solo riser", "Riser + palabra", "Toda la toma" }), 2));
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
    layout.add (std::make_unique<Float> (pid (ids::tremAccel), "Pump Speed Change", R (-1.f, 1.f, 0.001f), 0.f));
    pct (ids::tremWhen, "Pump Change When", 0.5f);
    pct (ids::lvFadeIn, "Riser Fade In", 0.f);
    pct (ids::lvFadeOut, "Riser Fade Out", 0.f);
    layout.add (std::make_unique<Choice> (pid (ids::panPat), "Pan Pattern",
        SA ({ "Apagado", "Izq > Der", "Der > Izq", U8 ("Vaivén"), U8 ("Vaivén acelerado"), U8 ("Vaivén frenado"), "Al azar suave" }), 0));
    pct (ids::panWidth, "Pan Width", 0.7f);
    layout.add (std::make_unique<Float> (pid (ids::outPan), "Pan", R (-1.f, 1.f, 0.01f), 0.f));
    layout.add (std::make_unique<Float> (pid (ids::panSpeed), "Pan Speed", R (0.5f, 8.f, 0.01f), 2.f));
    layout.add (std::make_unique<Choice> (pid (ids::tremWave), "Pump Shape", SA ({ "Onda", U8 ("Triángulo"), "Cuadrada", "Pulso", "Sidechain" }), 0));
    pct (ids::tremShape, "Pump Hardness", 0.35f);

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
    pct (ids::seqDens, "Seq Density", 0.55f);
    layout.add (std::make_unique<Int> (pid (ids::seqSlices), "Seq Slices", 2, 16, 8));
    pct (ids::seqGate, "Seq Gate", 0.7f);
    pct (ids::seqSwing, "Seq Swing", 0.f);
    pct (ids::seqAccel, "Seq Accel", 0.5f);
    layout.add (std::make_unique<Int> (pid (ids::seqSeed), "Seq Seed", 1, 99, 5));
    layout.add (std::make_unique<Int> (pid (ids::chopN), "Chop Repeats", 2, 32, 10));
    layout.add (std::make_unique<Float> (pid (ids::chopSemis), "Chop Pitch Travel", R (-24.f, 24.f, 0.5f), 12.f));
    pct (ids::chopGlide, "Chop Glide", 0.f);
    pct (ids::chopShrink, "Chop Shrink", 0.5f);
    pct (ids::chopJitter, "Chop Timing Play", 0.f);
    pct (ids::chopChaos, "Chop Pitch Chaos", 0.f);
    pct (ids::chopRatchet, "Chop Bursts", 0.f);
    pct (ids::chopRests, "Chop Rests", 0.f);
    pct (ids::chopSliceVar, "Chop Slice Variety", 0.f);
    pct (ids::chopZig, "Chop Zigzag", 0.f);
    layout.add (std::make_unique<Choice> (pid (ids::chopScale), "Chop Scale", juce::StringArray { "Libre", "Menor", "Mayor", "Quintas" }, 0));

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
        {
            apvts.addParameterListener (rp->paramID, this);
            paramIndex[rp->paramID] = (int) plist.size();
            plist.push_back (rp);
        }
    rebuildMirror();
    loadFavs();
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
        if (pos == 0 && capGetPpq.exchange (false))
        {
            capPpqTmp = -1e9;
            if (auto* ph = getPlayHead())
                if (auto ps = ph->getPosition())
                {
                    if (auto pq = ps->getPpqPosition()) capPpqTmp = *pq;
                    capBpmTmp = ps->getBpm().hasValue() ? *ps->getBpm() : (double) effBpm.load();
                    capBpbTmp = 4.0;
                    if (auto ts = ps->getTimeSignature()) capBpbTmp = ts->numerator * 4.0 / std::max (1, ts->denominator);
                    if (! ps->getIsPlaying()) capPpqTmp = -1e9;       // stopped transport: position means nothing
                }
        }
        const float* inL = buffer.getReadPointer (0);
        const float* inR = buffer.getReadPointer (nch > 1 ? 1 : 0);
        for (int i = 0; i < n; ++i)
        {
            if (pos >= capL.size()) { capturing = false; analysisPending = true; break; }
            capL[pos] = inL[i]; capR[pos] = inR[i]; ++pos;
        }
        capPos = pos;
    }

    // ---- preview: take + risers, with the pump applied live (so its knobs can be played with while listening)
    if (previewing.load())
    {
        const int mm = (int) getf (ids::monitor);
        const bool loopOn = getf (ids::loop) > 0.5f;
        const irk::Pump pump = livePump();
        const juce::ScopedTryLock tl (outLock);
        if (tl.isLocked())
        {
            const size_t total = outLenAtomic.load();
            if (total == 0) previewing = false;
            else
            {
                if (mm != 1) buffer.clear();
                size_t pos = previewPos.load();
                float* oL = buffer.getWritePointer (0);
                float* oR = buffer.getWritePointer (nch > 1 ? 1 : 0);
                const double sampleRate = takeSr;
                for (int i = 0; i < n; ++i)
                {
                    if (pos >= total)
                    {
                        if (loopOn) pos = 0; else { previewing = false; break; }
                    }
                    float l = pos < timeBuf.size() ? timeBuf.l[pos] : 0.f, r = pos < timeBuf.size() ? timeBuf.r[pos] : 0.f;
                    for (size_t k = 0; k < layers.size() && k < 8; ++k)
                    {
                        const auto& ly = layers[k];
                        if (pos < ly.start || pos >= ly.start + ly.len) continue;
                        const size_t idx = pos - ly.start;
                        const float g = irk::pumpGain (pump, (double) idx, (double) ly.len, sampleRate);
                        gSm[k] += (g - gSm[k]) * 0.08f;                 // tiny smoothing so live changes never click
                        float pl = 1.f, pr = 1.f;
                        if (pump.panActive()) irk::panGains (irk::panPos (pump, (double) idx, (double) ly.len), pl, pr);
                        l += ly.data.l[idx] * gSm[k] * pl; r += ly.data.r[idx] * gSm[k] * pr;
                    }
                    oL[i] += std::clamp (l, -1.f, 1.f);
                    if (nch > 1) oR[i] += std::clamp (r, -1.f, 1.f);
                    ++pos;
                }
                previewPos = pos;
            }
        }
    }

    // ---- the selected piece of the take, played on its own
    if (piecePlaying.load())
    {
        const int mm = (int) getf (ids::monitor);
        const bool loopOn = getf (ids::loop) > 0.5f;
        const juce::ScopedTryLock tl (outLock);
        if (tl.isLocked() && ! pieceBuf.empty())
        {
            if (mm != 1) buffer.clear();
            size_t pos = piecePos.load();
            float* oL = buffer.getWritePointer (0);
            float* oR = buffer.getWritePointer (nch > 1 ? 1 : 0);
            for (int i = 0; i < n; ++i)
            {
                if (pos >= pieceBuf.size()) { if (loopOn) pos = 0; else { piecePlaying = false; break; } }
                oL[i] += pieceBuf.l[pos];
                if (nch > 1) oR[i] += pieceBuf.r[pos];
                ++pos;
            }
            piecePos = pos;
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

irk::Pump IrkRiserAudioProcessor::livePump() const
{
    irk::Params p;
    p.mode = getf (ids::mode) > 0.5f ? irk::Mode::Stutter : irk::Mode::Riser;
    p.type = (irk::Type) juce::jlimit (0, (int) irk::Type::Count - 1, (int) getf (ids::type));
    p.bpm = std::max (20.0, effBpm.load());
    p.tremOn = getf (ids::tremOn) > 0.5f;
    p.tremRateBeats = rateBeatsTable[juce::jlimit (0, 6, (int) getf (ids::tremRate))];
    p.tremDepth = getf (ids::tremDepth); p.tremAccel = getf (ids::tremAccel); p.tremWhen = getf (ids::tremWhen);
    p.tremWave = juce::jlimit (0, 4, (int) getf (ids::tremWave)); p.tremShape = getf (ids::tremShape);
    p.tremWhen = getf (ids::tremWhen); p.lvFadeIn = getf (ids::lvFadeIn); p.lvFadeOut = getf (ids::lvFadeOut);
    p.panPat = juce::jlimit (0, 6, (int) getf (ids::panPat)); p.panWidth = getf (ids::panWidth); p.panSpeed = getf (ids::panSpeed);
    p.outPan = getf (ids::outPan);
    return irk::pumpOf (p);
}

void IrkRiserAudioProcessor::toggleExtraWord (size_t sample)
{
    beginUndoBurst();
    {
        juce::ScopedLock sl (dataLock);
        if (! take) return;
        const irk::Seg* hit = nullptr;
        for (auto& w : words) if (sample >= w.a && sample <= w.b) { hit = &w; break; }
        if (hit == nullptr) return;
        if (hit->a == selA && hit->b == selB) return;           // already the main one
        bool removed = false;
        for (size_t k = 0; k < extras.size(); ++k)
            if (extras[k].a == hit->a && extras[k].b == hit->b) { extras.erase (extras.begin() + (long) k); removed = true; break; }
        if (! removed && extras.size() < 3) extras.push_back (*hit);
        cursorUser = false;
    }
    autoPreview = true;
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::seekPreview (float f)
{
    const size_t len = outLenAtomic.load();
    if (len == 0) return;
    cursor = juce::jlimit (0.f, 0.999f, f);
    cursorUser = true;
    previewPos = (size_t) ((double) cursor.load() * (double) len);
    piecePlaying = false;
    previewing = true;
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::startCapture()
{
    previewing = false;
    capPos = 0;
    capGetPpq = true;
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
        extras.clear(); outView = OutView();
    }
    {
        juce::ScopedLock sl (outLock);
        timeBuf.clear(); layers.clear(); expBuf.clear(); outLenAtomic = 0;
    }
    uiVersion++;
}

void IrkRiserAudioProcessor::setTake (irk::Buf&& b)
{
    auto words2 = irk::detectWords (b, sr);
    const auto sel = irk::pickDefaultWord (b, words2, sr);
    std::vector<float> mn, mx;
    peaksOf (b, mn, mx, 6000);
    {
        juce::ScopedLock sl (dataLock);
        take = std::make_shared<const irk::Buf> (std::move (b));
        words = std::move (words2);
        selA = sel.a; selB = sel.b;
        extras.clear();
        beat0 = -1e9; dropBar = -1;
        cursorUser = false;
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
        peaksOf (nb, takeMin, takeMax, 6000);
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
    beginUndoBurst();
    {
        juce::ScopedLock sl (dataLock);
        if (! take) return;
        if (a > b) std::swap (a, b);
        b = std::min (b, take->size());
        const size_t minLen = (size_t) (0.04 * takeSr);       // tiny pieces are valid (stutters), just never empty
        if (b < a + minLen) { if (a + minLen <= take->size()) b = a + minLen; else { b = take->size(); a = b > minLen ? b - minLen : 0; } }
        if (b <= a + 64) return;
        selA = a; selB = b;
        extras.clear();
        cursorUser = false;
    }
    renderPending = true;
    uiVersion++;
}

// ------------------------------------------------------------------------------------------------
irk::Params IrkRiserAudioProcessor::buildParams() const
{
    irk::Params p;
    p.mode = getf (ids::mode) > 0.5f ? irk::Mode::Stutter : irk::Mode::Riser;
    p.type = (irk::Type) juce::jlimit (0, (int) irk::Type::Count - 1, (int) getf (ids::type));
    p.bpm = std::max (20.0, effBpm.load());
    p.lengthBeats = lengthBeatsTable[juce::jlimit (0, 9, (int) getf (ids::length))];
    p.size = getf (ids::size); p.tone = getf (ids::tone); p.width = getf (ids::width); p.build = getf (ids::build);
    p.dryAtEnd = false;
    p.tremWave = juce::jlimit (0, 4, (int) getf (ids::tremWave)); p.tremShape = getf (ids::tremShape);
    p.pitchCurve = getf (ids::curve); p.hpRise = getf (ids::hpRise); p.drive = getf (ids::drive);
    p.endFade = getf (ids::endFade); p.echoOn = getf (ids::echoOn) > 0.5f; p.echoMix = getf (ids::echoMix);
    p.pitchRise = getf (ids::pitch); p.sweep = getf (ids::sweep); p.noise = getf (ids::noise);
    p.tremOn = getf (ids::tremOn) > 0.5f;
    p.tremRateBeats = rateBeatsTable[juce::jlimit (0, 6, (int) getf (ids::tremRate))];
    p.tremDepth = getf (ids::tremDepth); p.tremAccel = getf (ids::tremAccel);
    p.phaserOn = getf (ids::phaserOn) > 0.5f; p.phaserMix = getf (ids::phaserMix);
    p.chorusOn = getf (ids::chorusOn) > 0.5f; p.chorusMix = getf (ids::chorusMix);
    p.lowCutHz = getf (ids::lowCut); p.levelDb = getf (ids::level);
    p.seqDens = getf (ids::seqDens); p.seqSlices = (int) getf (ids::seqSlices); p.seqGate = getf (ids::seqGate);
    p.seqSwing = getf (ids::seqSwing); p.seqAccel = getf (ids::seqAccel); p.seqSeed = (uint32_t) getf (ids::seqSeed);
    p.chopN = (int) getf (ids::chopN); p.chopSemis = getf (ids::chopSemis); p.chopGlide = getf (ids::chopGlide);
    p.chopShrink = getf (ids::chopShrink);
    p.chopJitter = getf (ids::chopJitter); p.chopChaos = getf (ids::chopChaos); p.chopRatchet = getf (ids::chopRatchet);
    p.chopRests = getf (ids::chopRests); p.chopSliceVar = getf (ids::chopSliceVar); p.chopZig = getf (ids::chopZig); p.chopScale = (int) getf (ids::chopScale);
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
    beat0 = capPpqTmp; beatBpm = capBpmTmp; beatBpb = capBpbTmp;
}

static std::vector<float> envOf (const irk::Buf& b, size_t start, size_t total, bool timeline)
{
    // max |sample| per column, either over the whole timeline (columns outside the buffer stay 0) or over the buffer itself
    std::vector<float> e ((size_t) kPeakCols, 0.f);
    const size_t span = timeline ? std::max<size_t> (1, total) : std::max<size_t> (1, b.size());
    for (int c = 0; c < kPeakCols; ++c)
    {
        const size_t a0 = (size_t) ((double) span * c / kPeakCols), a1 = std::max (a0 + 1, (size_t) ((double) span * (c + 1) / kPeakCols));
        const size_t lo = timeline ? std::max (a0, start) : a0, hi = timeline ? std::min (a1, start + b.size()) : std::min (a1, b.size());
        float m = 0.f;
        for (size_t i = lo; i < hi; ++i)
        {
            const size_t k = timeline ? i - start : i;
            m = std::max (m, 0.5f * (std::fabs (b.l[k]) + std::fabs (b.r[k])));
        }
        e[(size_t) c] = m;
    }
    return e;
}

void IrkRiserAudioProcessor::doRender()
{
    std::shared_ptr<const irk::Buf> t;
    size_t a, b;
    std::vector<irk::Seg> ex;
    {
        juce::ScopedLock sl (dataLock);
        t = take; a = selA; b = selB; ex = extras;
    }
    if (! t) return;
    irk::Params p = buildParams();
    p.tremExternal = true;                                  // the pump is applied live while playing
    const bool riserMode = p.mode == irk::Mode::Riser;
    const int listenMode = juce::jlimit (0, 2, (int) getf (ids::listen));
    const bool ctxOn = listenMode > 0 && riserMode;
    const int mm = (int) getf (ids::monitor);
    const size_t nTake = t->size();

    std::vector<irk::Seg> segs { { a, b } };
    if (ctxOn) for (auto& e : ex) segs.push_back (e);

    std::vector<irk::Buf> risers;
    const bool fitOn = riserMode && getf (ids::fit) > 0.5f && beat0.load() > -1e8;
    dropBar = -1;
    for (size_t si = 0; si < segs.size(); ++si)
    {
        auto& sg = segs[si];
        irk::Params ps = p;
        if (fitOn)
        {
            const double bpb = std::max (1.0, beatBpb.load());
            const double wordBeat = beat0.load() + (double) sg.a / takeSr * beatBpm.load() / 60.0;
            double startBar = std::floor ((wordBeat - p.lengthBeats) / bpb + 0.5) * bpb;
            double L = wordBeat - startBar;
            while (L < 1.0) { startBar -= bpb; L = wordBeat - startBar; }
            ps.lengthBeats = L;
            if (si == 0) { dropBar = (int) std::floor (startBar / bpb + 1e-6) + 1; dropBeat = (float) (startBar - std::floor (startBar / bpb + 1e-6) * bpb) + 1.f; }
        }
        auto r = irk::render (*t, sg.a, sg.b, ps, takeSr);
        if (! r.empty()) risers.push_back (std::move (r));
    }
    if (risers.empty()) return;

    irk::Buf tb;
    std::vector<Layer> ly (risers.size());
    std::vector<size_t> selStarts (risers.size(), 0);
    size_t total = 0, pre = 0;

    if (ctxOn)
    {
        // full take with the risers landing exactly on their words
        for (size_t j = 0; j < risers.size(); ++j) pre = std::max (pre, risers[j].size() > segs[j].a ? risers[j].size() - segs[j].a : (size_t) 0);
        total = pre + nTake;
        tb.resize (total);
        if (listenMode == 2)
            for (size_t i = 0; i < nTake; ++i) { tb.l[pre + i] = t->l[i]; tb.r[pre + i] = t->r[i]; }
        else
        {   // only the chosen word(s): the rest of the take is muted so nothing else leaks into the riser
            const size_t fe = (size_t) (0.006 * takeSr);
            for (auto& sg : segs)
                for (size_t i = sg.a; i < std::min (sg.b, nTake); ++i)
                {
                    float g = 1.f;
                    if (i - sg.a < fe) g = (float) (i - sg.a) / (float) fe;
                    if (sg.b - i < fe) g = std::min (g, (float) (sg.b - i) / (float) fe);
                    tb.l[pre + i] = t->l[i] * g; tb.r[pre + i] = t->r[i] * g;
                }
        }
        const size_t nOut = (size_t) (0.030 * takeSr), nIn = (size_t) (0.006 * takeSr);
        for (size_t j = 0; j < risers.size(); ++j)
        {
            const size_t L = risers[j].size();
            float selPk = 0.f;
            for (size_t i = segs[j].a; i < std::min (segs[j].b, nTake); ++i) selPk = std::max ({ selPk, std::fabs (t->l[i]), std::fabs (t->r[i]) });
            const float gain = selPk > 1e-4f ? selPk / 0.89f : 1.f;
            ly[j].start = pre + segs[j].a - L; ly[j].len = L; selStarts[j] = pre + segs[j].a;
            ly[j].data = risers[j];
            for (size_t i = 0; i < L; ++i)
            {
                float g = gain;
                if (i < nIn) g *= 0.5f * (1.f - std::cos (juce::MathConstants<float>::pi * (float) i / (float) nIn));
                if (i + nOut >= L) g *= 0.5f * (1.f + std::cos (juce::MathConstants<float>::pi * (float) (i + nOut - L) / (float) nOut));
                ly[j].data.l[i] *= g; ly[j].data.r[i] *= g;
            }
        }
        // headroom: worst case (no pump) must not clip
        irk::Buf worst = tb;
        for (auto& l : ly) for (size_t i = 0; i < l.len; ++i) { worst.l[l.start + i] += l.data.l[i]; worst.r[l.start + i] += l.data.r[i]; }
        const float pk = irk::detail::peakOf (worst);
        if (pk > 0.95f) { const float k = 0.95f / pk; for (auto& l : ly) for (size_t i = 0; i < l.len; ++i) { l.data.l[i] *= k; l.data.r[i] *= k; } for (size_t i = 0; i < tb.size(); ++i) { tb.l[i] *= k; tb.r[i] *= k; } }
    }
    else if (riserMode && mm == 2)
    {
        irk::Buf dry = irk::slice (*t, a, b);
        const float pk = irk::detail::peakOf (dry);
        if (pk > 1e-6f) for (size_t i = 0; i < dry.size(); ++i) { dry.l[i] *= 0.89f / pk; dry.r[i] *= 0.89f / pk; }
        irk::detail::fadeEdges (dry, 96, 192);
        const size_t gap = (size_t) (0.35 * takeSr);
        total = dry.size() + gap + risers[0].size();
        tb.resize (total);
        irk::detail::addInto (tb, dry, 0);
        ly.resize (1);
        ly[0].start = dry.size() + gap; ly[0].len = risers[0].size(); ly[0].data = risers[0]; selStarts[0] = 0;
    }
    else
    {
        total = risers[0].size();
        ly.resize (1);
        ly[0].start = 0; ly[0].len = total; ly[0].data = risers[0]; selStarts[0] = 0;
    }

    OutView ov;
    ov.len = total; ov.pre = pre;
    peaksOf (tb, ov.tlMin, ov.tlMax);
    for (size_t j = 0; j < ly.size(); ++j)
    {
        LayerView lv;
        lv.start = ly[j].start; lv.len = ly[j].len; lv.selStart = selStarts[j];
        lv.envTL = envOf (ly[j].data, ly[j].start, total, true);
        lv.envOwn = envOf (ly[j].data, 0, 0, false);
        ov.layers.push_back (std::move (lv));
    }
    irk::Buf prim = risers[0];

    {
        juce::ScopedLock sl (outLock);
        timeBuf = std::move (tb);
        layers = std::move (ly);
        expBuf = std::move (prim);
        outLenAtomic = total;
        std::fill (std::begin (gSm), std::end (gSm), 1.f);
        if (previewPos.load() >= total) previewPos = 0;
        if (! cursorUser.load())
        {
            size_t first = layers.empty() ? 0 : layers[0].start;
            for (auto& l : layers) first = std::min (first, l.start);
            cursor = ctxOn ? std::max (0.f, (float) ((double) first - 0.6 * takeSr) / (float) std::max<size_t> (1, total)) : 0.f;
        }
        if (autoPreview.exchange (false)) { previewPos = (size_t) ((double) cursor.load() * (double) total); previewing = true; }
    }
    {
        juce::ScopedLock sl (dataLock);
        outView = std::move (ov);
    }
    uiVersion++;
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::startPreview()
{
    if (! hasOutput()) return;
    previewPos = (size_t) ((double) cursor.load() * (double) std::max (outLenAtomic.load(), (size_t) 1));
    piecePlaying = false;
    previewing = true;
}

void IrkRiserAudioProcessor::togglePlay()
{
    if (previewing.load()) { previewing = false; return; }
    startPreview();
}

float IrkRiserAudioProcessor::previewFraction() const
{
    const size_t len = outLenAtomic.load();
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
        copy = expBuf;                                      // primary riser alone: the vocal is already in the DAW
    }
    if (! copy.empty())
    {   // bake the pump in, keeping the loudness of the riser
        const irk::Pump pump = livePump();
        if (pump.active() || pump.panActive())
        {
            const float before = irk::detail::peakOf (copy);
            for (size_t i = 0; i < copy.size(); ++i)
            {
                const float g = irk::pumpGain (pump, (double) i, (double) copy.size(), takeSr);
                float pl = 1.f, pr = 1.f;
                if (pump.panActive()) irk::panGains (irk::panPos (pump, (double) i, (double) copy.size()), pl, pr);
                copy.l[i] *= g * pl; copy.r[i] *= g * pr;
            }
            const float after = irk::detail::peakOf (copy);
            if (after > 1e-6f) for (size_t i = 0; i < copy.size(); ++i) { copy.l[i] *= before / after; copy.r[i] *= before / after; }
        }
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
        s.takeMin = takeMin; s.takeMax = takeMax; s.out = outView; s.extras = extras;
        s.words = words; s.selA = selA; s.selB = selB; s.sr = takeSr;
        s.hasTake = take != nullptr; s.takeLen = take ? take->size() : 0;
    }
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
            if (id == ids::bpm || id == ids::bpmAuto || id == ids::monitor || id == ids::loop || id == ids::listen || id == ids::fit || id == ids::outPan) continue;
            rp->beginChangeGesture();
            rp->setValueNotifyingHost (rp->getDefaultValue());
            rp->endChangeGesture();
        }
}

bool IrkRiserAudioProcessor::presetInCats (int idx, const std::vector<juce::String>& cats) const
{
    const auto& list = irkPresets();
    if (idx < 0 || idx >= (int) list.size()) return false;
    for (auto& c : cats) if (c == juce::String (list[(size_t) idx].category)) return true;
    return false;
}

void IrkRiserAudioProcessor::stepInGroup (const std::vector<juce::String>& cats, int delta)
{
    std::vector<int> idx;
    const int n = (int) irkPresets().size();
    for (int i = 0; i < n; ++i) if (presetInCats (i, cats)) idx.push_back (i);
    if (idx.empty()) return;
    int pos = -1;
    for (int k = 0; k < (int) idx.size(); ++k) if (idx[(size_t) k] == currentPreset) pos = k;
    const int m = (int) idx.size();
    if (pos < 0) pos = delta > 0 ? -1 : 0;
    applyPreset (idx[(size_t) (((pos + delta) % m + m) % m)]);
}

void IrkRiserAudioProcessor::selectType (int t)
{
    beginUndoBurst();
    const auto& list = irkPresets();
    const float modeV = getf (ids::mode);
    resetSoundParams();
    if (auto* mp = apvts.getParameter (ids::mode)) { mp->beginChangeGesture(); mp->setValueNotifyingHost (mp->convertTo0to1 (modeV)); mp->endChangeGesture(); }
    int found = -1;                                   // start from the first riser preset that uses this type, so it sounds as designed
    for (int i = 0; i < (int) list.size() && found < 0; ++i)
    {
        bool match = false, stut = false;
        for (auto& kv : list[(size_t) i].values)
        {
            const juce::String k (kv.first);
            if (k == "type" && juce::roundToInt (kv.second) == t) match = true;
            if (k == "mode" && kv.second > 0.5f) stut = true;
        }
        if (match && ! stut) found = i;
    }
    bool typeSet = false;
    if (found >= 0)
        for (auto& kv : list[(size_t) found].values)
            if (auto* rp = apvts.getParameter (kv.first))
            {
                rp->beginChangeGesture(); rp->setValueNotifyingHost (rp->convertTo0to1 (kv.second)); rp->endChangeGesture();
                if (juce::String (kv.first) == "type") typeSet = true;
            }
    if (! typeSet)
        if (auto* rp = apvts.getParameter (ids::type)) { rp->beginChangeGesture(); rp->setValueNotifyingHost (rp->convertTo0to1 ((float) t)); rp->endChangeGesture(); }
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::applyPreset (int index)
{
    beginUndoBurst();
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
    {   bool stut = false; for (auto& kv : list[(size_t) index].values) if (juce::String (kv.first) == "mode" && kv.second > 0.5f) stut = true;
        lastPresetForMode[stut ? 1 : 0] = index; }
    cursorUser = false;
    autoPreview = true;               // hear every preset immediately: fast A/B-ing
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::randomize()
{
    beginUndoBurst();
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
        const bool seqPick = chance (0.35f);
        const int t = seqPick ? 6 + r.nextInt ((int) irk::Type::Count - 6) : r.nextInt (6);
        if (seqPick)
        {
            setV ("seqDens", rnd (0.3f, 0.9f)); setV ("seqSlices", (float) (4 + r.nextInt (9))); setV ("seqGate", rnd (0.4f, 0.95f));
            setV ("seqSwing", chance (0.4f) ? rnd (0.1f, 0.5f) : 0.f); setV ("seqAccel", rnd (0.25f, 0.9f)); setV ("seqSeed", (float) (1 + r.nextInt (99)));
            setV ("chopN", (float) (6 + r.nextInt (14))); setV ("chopSemis", (chance (0.25f) ? -1.f : 1.f) * (float) (5 + r.nextInt (20)));
            setV ("chopShrink", rnd (0.2f, 1.f)); setV ("chopJitter", rnd (0.f, 0.6f)); setV ("chopRatchet", rnd (0.f, 0.6f)); setV ("chopRests", rnd (0.f, 0.4f));
            setV ("chopSliceVar", rnd (0.f, 0.7f)); setV ("chopChaos", rnd (0.f, 0.5f)); setV ("chopZig", rnd (0.f, 0.5f));
            setV ("pitch", chance (0.5f) ? rnd (3.f, 19.f) : 0.f);
        }
        setV ("type", (float) t); setV ("length", (float) (3 + r.nextInt (7)));
        setV ("build", rnd (0.2f, 0.95f));
        if (chance (0.4f)) { setV ("pitch", rnd (3.f, 19.f)); setV ("curve", rnd (0.2f, 0.9f)); }
        setV ("sweep", chance (0.6f) ? rnd (0.1f, 0.8f) : 0.f);
        if (chance (0.35f)) setV ("hpRise", rnd (0.2f, 0.7f));
        if (chance (0.25f)) setV ("noise", rnd (0.1f, 0.5f));
        if (chance (0.15f) || t == 4) { setV ("tremOn", 1.f); setV ("tremRate", (float) r.nextInt (6)); setV ("tremDepth", rnd (0.5f, 1.f)); setV ("tremAccel", rnd (0.f, 0.8f)); }
        if (chance (0.25f)) setV ("endFade", rnd (0.1f, 0.6f));
    }
    if (chance (0.2f)) { setV ("phaserOn", 1.f); setV ("phaserMix", rnd (0.3f, 0.8f)); }
    if (chance (0.25f)) { setV ("chorusOn", 1.f); setV ("chorusMix", rnd (0.25f, 0.7f)); }
    if (chance (0.2f)) { setV ("echoOn", 1.f); setV ("echoMix", rnd (0.25f, 0.6f)); }
    if (chance (0.2f)) setV ("drive", rnd (0.1f, 0.6f));
    autoPreview = false;              // the dice only prepares the sound: the user presses play when they want
    renderPending = true;
    uiVersion++;
}

static bool presetIsStutter (const IrkPreset& p)
{
    for (auto& kv : p.values) if (juce::String (kv.first) == "mode" && kv.second > 0.5f) return true;
    return false;
}

void IrkRiserAudioProcessor::stepPreset (int delta)
{
    // step only inside the current mode (riser presets or stutter presets), so the < > arrows never jump out of it
    const auto& list = irkPresets();
    const bool st = getf (ids::mode) > 0.5f;
    std::vector<int> idx;
    for (int i = 0; i < (int) list.size(); ++i) if (presetIsStutter (list[(size_t) i]) == st) idx.push_back (i);
    if (idx.empty()) return;
    int pos = -1;
    for (int k = 0; k < (int) idx.size(); ++k) if (idx[(size_t) k] == currentPreset) pos = k;
    const int n = (int) idx.size();
    if (pos < 0) pos = delta > 0 ? -1 : 0;
    applyPreset (idx[(size_t) (((pos + delta) % n + n) % n)]);
}

void IrkRiserAudioProcessor::onModeChanged (bool stutter)
{
    const auto& list = irkPresets();
    if (list.empty()) return;
    if (presetIsStutter (list[(size_t) juce::jlimit (0, (int) list.size() - 1, currentPreset)]) == stutter) return;
    int target = lastPresetForMode[stutter ? 1 : 0];
    if (target < 0)
        for (int i = 0; i < (int) list.size(); ++i) if (presetIsStutter (list[(size_t) i]) == stutter) { target = i; break; }
    if (target >= 0) applyPreset (target);
}

void IrkRiserAudioProcessor::resetSelection()
{
    beginUndoBurst();
    {
        juce::ScopedLock sl (dataLock);
        if (! take || words.empty()) return;
        const auto d = irk::pickDefaultWord (*take, words, takeSr);
        selA = d.a; selB = d.b;
        extras.clear();
        cursorUser = false;
    }
    renderPending = true;
    uiVersion++;
}

// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    state.setProperty ("editorW", editorW, nullptr);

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
        if (beat0.load() > -1e8)
        {
            tv.setProperty ("beat0", beat0.load() + (double) start / takeSr * beatBpm.load() / 60.0, nullptr);
            tv.setProperty ("beatBpm", beatBpm.load(), nullptr);
            tv.setProperty ("beatBpb", beatBpb.load(), nullptr);
        }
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
    double bufSr = sr, rb0 = -1e9, rbBpm = 120.0, rbBpb = 4.0;
    if (tv.isValid())
    {
        rb0 = (double) tv.getProperty ("beat0", -1e9); rbBpm = (double) tv.getProperty ("beatBpm", 120.0); rbBpb = (double) tv.getProperty ("beatBpb", 4.0);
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
    editorW = (int) vt.getProperty ("editorW", 0);
    undoStack.clear(); redoStack.clear();
    rebuildMirror();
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
        beat0 = rb0; beatBpm = rbBpm; beatBpb = rbBpb;
        if (b > a) setSelection (a, b);
    }
    renderPending = true;
}

juce::AudioProcessorEditor* IrkRiserAudioProcessor::createEditor() { return new IrkRiserAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IrkRiserAudioProcessor(); }


// ------------------------------------------------------------------------------------------------
// Piece of the take on its own
// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::playPiece()
{
    autoPreview = false;
    if (piecePlaying.load()) { piecePlaying = false; return; }
    irk::Buf b;
    size_t a = 0;
    {
        juce::ScopedLock sl (dataLock);
        if (! take) return;
        a = selA;
        b = irk::slice (*take, selA, std::min (selB, take->size()));
    }
    if (b.size() < 64) return;
    irk::detail::fadeEdges (b, (size_t) (0.004 * takeSr), (size_t) (0.008 * takeSr));
    const float pk = irk::detail::peakOf (b);
    if (pk > 1e-6f) for (size_t i = 0; i < b.size(); ++i) { b.l[i] *= 0.9f / pk; b.r[i] *= 0.9f / pk; }
    {
        const juce::ScopedLock sl (outLock);
        pieceBuf = std::move (b);
        pieceFrom = a;
        piecePos = 0;
    }
    previewing = false;
    piecePlaying = true;
}

// ------------------------------------------------------------------------------------------------
// Undo / redo: a light snapshot (parameter values + selection + preset number) per burst of changes
// ------------------------------------------------------------------------------------------------
void IrkRiserAudioProcessor::rebuildMirror()
{
    mirror.assign (plist.size(), 0.f);
    for (size_t i = 0; i < plist.size(); ++i) mirror[i] = plist[i]->getValue();
}

IrkRiserAudioProcessor::UndoState IrkRiserAudioProcessor::captureMirror()
{
    UndoState u;
    u.vals = mirror;
    juce::ScopedLock sl (dataLock);
    u.selA = selA; u.selB = selB; u.extras = extras; u.preset = currentPreset;
    return u;
}

IrkRiserAudioProcessor::UndoState IrkRiserAudioProcessor::captureLive()
{
    UndoState u;
    u.vals.resize (plist.size());
    for (size_t i = 0; i < plist.size(); ++i) u.vals[i] = plist[i]->getValue();
    juce::ScopedLock sl (dataLock);
    u.selA = selA; u.selB = selB; u.extras = extras; u.preset = currentPreset;
    return u;
}

void IrkRiserAudioProcessor::beginUndoBurst()
{
    if (restoring || ! juce::MessageManager::getInstance()->isThisTheMessageThread()) return;
    const auto now = juce::Time::getMillisecondCounter();
    if (now - lastChangeMs > 600 || undoStack.empty())
    {
        undoStack.push_back (captureMirror());
        if (undoStack.size() > 80) undoStack.erase (undoStack.begin());
    }
    redoStack.clear();
    lastChangeMs = now;
}

void IrkRiserAudioProcessor::noteParam (const juce::String& id)
{
    auto it = paramIndex.find (id);
    if (it == paramIndex.end()) return;
    const int k = it->second;
    if (! restoring && undoable (id)) beginUndoBurst();
    // the mirror must hold the value from BEFORE the next change, so it is refreshed after the burst check
    mirror[(size_t) k] = plist[(size_t) k]->getValue();
}

void IrkRiserAudioProcessor::applyUndoState (const UndoState& u)
{
    restoring = true;
    for (size_t i = 0; i < plist.size() && i < u.vals.size(); ++i)
    {
        if (! undoable (plist[i]->paramID)) continue;
        if (std::abs (plist[i]->getValue() - u.vals[i]) < 1e-6f) continue;
        plist[i]->beginChangeGesture(); plist[i]->setValueNotifyingHost (u.vals[i]); plist[i]->endChangeGesture();
    }
    {
        juce::ScopedLock sl (dataLock);
        if (take) { selA = std::min (u.selA, take->size()); selB = std::min (std::max (u.selB, selA + 1), take->size()); extras = u.extras; }
        currentPreset = u.preset;
        cursorUser = false;
    }
    rebuildMirror();
    restoring = false;
    lastChangeMs = 0;
    autoPreview = false;
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::undo()
{
    if (undoStack.empty()) return;
    redoStack.push_back (captureLive());
    const auto u = undoStack.back();
    undoStack.pop_back();
    applyUndoState (u);
}

void IrkRiserAudioProcessor::redo()
{
    if (redoStack.empty()) return;
    undoStack.push_back (captureLive());
    const auto u = redoStack.back();
    redoStack.pop_back();
    applyUndoState (u);
}


// ======================================================================= favourites
juce::File IrkRiserAudioProcessor::favFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("IRK.STUDIOS").getChildFile ("riser_favoritos.json");
}

void IrkRiserAudioProcessor::loadFavs()
{
    favs.clear();
    auto f = favFile();
    if (! f.existsAsFile()) return;
    auto v = juce::JSON::parse (f);
    if (! v.isArray()) return;
    for (int i = 0; i < v.size(); ++i)
    {
        auto o = v[i];
        if (! o.isObject()) continue;
        Fav fv;
        fv.name = o.getProperty ("name", "Favorito").toString();
        fv.base = (int) o.getProperty ("base", 0);
        if (auto* vo = o.getProperty ("vals", juce::var()).getDynamicObject())
            for (auto& kv : vo->getProperties())
                if (apvts.getParameter (kv.name.toString()) != nullptr) fv.vals.push_back ({ kv.name.toString(), (float) (double) kv.value });
        if (! fv.vals.empty()) favs.push_back (std::move (fv));
    }
}

void IrkRiserAudioProcessor::saveFavs() const
{
    juce::Array<juce::var> arr;
    for (auto& fv : favs)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("name", fv.name);
        o->setProperty ("base", fv.base);
        auto* vo = new juce::DynamicObject();
        for (auto& kv : fv.vals) vo->setProperty (juce::Identifier (kv.first), (double) kv.second);
        o->setProperty ("vals", juce::var (vo));
        arr.add (juce::var (o));
    }
    auto f = favFile();
    f.getParentDirectory().createDirectory();
    f.replaceWithText (juce::JSON::toString (juce::var (arr)));
}

int IrkRiserAudioProcessor::favMatch() const
{
    for (size_t i = 0; i < favs.size(); ++i)
    {
        bool same = true;
        for (auto& kv : favs[i].vals)
        {
            auto it = paramIndex.find (kv.first);
            if (it == paramIndex.end()) continue;
            if (std::abs (plist[(size_t) it->second]->getValue() - kv.second) > 0.004f) { same = false; break; }
        }
        if (same) return (int) i;
    }
    return -1;
}

void IrkRiserAudioProcessor::toggleFavNow()
{
    const int m = favMatch();
    if (m >= 0) { removeFav (m); return; }
    Fav fv;
    const auto& list = irkPresets();
    fv.base = juce::jlimit (0, (int) list.size() - 1, currentPreset);
    juce::String base = list.empty() ? juce::String ("Favorito") : juce::String (list[(size_t) fv.base].name);
    juce::String nm = base;
    for (int n = 2;; ++n)
    {
        bool used = false;
        for (auto& o : favs) if (o.name == nm) used = true;
        if (! used) break;
        nm = base + " " + juce::String (n);
    }
    fv.name = nm;
    for (auto* rp : plist) if (favParam (rp->paramID)) fv.vals.push_back ({ rp->paramID, rp->getValue() });
    favs.push_back (std::move (fv));
    saveFavs();
    favPopAt = juce::Time::getMillisecondCounter();
    uiVersion++;
}

void IrkRiserAudioProcessor::removeFav (int i)
{
    if (i < 0 || i >= (int) favs.size()) return;
    favs.erase (favs.begin() + i);
    saveFavs();
    uiVersion++;
}

void IrkRiserAudioProcessor::applyFav (int i)
{
    if (i < 0 || i >= (int) favs.size()) return;
    beginUndoBurst();
    const auto fv = favs[(size_t) i];
    for (auto& kv : fv.vals)
        if (auto* rp = apvts.getParameter (kv.first))
        {
            if (std::abs (rp->getValue() - kv.second) < 1e-6f) continue;
            rp->beginChangeGesture(); rp->setValueNotifyingHost (kv.second); rp->endChangeGesture();
        }
    const auto& list = irkPresets();
    if (! list.empty()) currentPreset = juce::jlimit (0, (int) list.size() - 1, fv.base);
    {
        bool stut = getf (ids::mode) > 0.5f;
        lastPresetForMode[stut ? 1 : 0] = currentPreset;
    }
    cursorUser = false;
    autoPreview = true;
    renderPending = true;
    uiVersion++;
}

void IrkRiserAudioProcessor::stepFav (int delta)
{
    if (favs.empty()) return;
    const int n = (int) favs.size();
    int m = favMatch();
    if (m < 0) m = delta > 0 ? -1 : 0;
    applyFav (((m + delta) % n + n) % n);
}
