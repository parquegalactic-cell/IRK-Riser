// IRK Riser - DSP engine (pure C++17, no JUCE dependency so it can be unit-tested anywhere)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace irk
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

// ----------------------------------------------------------------------------------------------
struct Buf
{
    std::vector<float> l, r;
    size_t size() const { return l.size(); }
    bool empty() const { return l.empty(); }
    void resize (size_t n) { l.assign (n, 0.f); r.assign (n, 0.f); }
    void clear() { l.clear(); r.clear(); }
};

struct Seg { size_t a = 0, b = 0; };

enum class Mode { Riser = 0, Stutter = 1 };
enum class Type { CleanReverse = 0, ShimmerWash, StutterBuild, GranularSwell, GatedPulse, TapeRise,
                  // sequencer family (cut the take into pieces and arrange them)
                  HypeRepeat, Siren, RandomChops, Roll, TapeStop, ChopsTrap, Chops4x4, ChopsSync, VoiceRolls, VoiceMelody, ChopsChaos,
                  BeatCuts, BeatStutter, BeatRoll, ReverseDrop,
                  ChopRise, Count };
inline bool isSeqType (Type t) { return (int) t >= (int) Type::HypeRepeat; }

inline const char* typeName (int t)
{
    static const char* n[] = { "CLEAN REVERSE", "SHIMMER WASH", "STUTTER BUILD", "GRANULAR SWELL", "GATED PULSE", "TAPE RISE",
                               "HYPE REPETIDO", "SIRENA", "TROCITOS AL AZAR", "ROLL ACELERADO", "TAPE STOP", "CHOPS TRAP", "CHOPS 4x4", "CHOPS SINCOPADOS",
                               "VOZ EN ROLLS", "MELODIA DE VOZ", "CHOPS CAOTICOS", "BEAT: CORTES", "BEAT: STUTTER", "BEAT: ROLL DE CAJA", "BEAT: REVERSO + DROP", "CORTES + PITCH" };
    return n[std::clamp (t, 0, (int) Type::Count - 1)];
}

struct Params
{
    Mode mode = Mode::Riser;
    Type type = Type::CleanReverse;
    double bpm = 120.0;
    double lengthBeats = 8.0;      // riser length in beats (4/4)

    // reverb / body
    float size = 0.7f;             // 0..1
    float tone = 0.6f;             // 0 dark .. 1 bright
    float width = 1.0f;            // 0..2
    float build = 0.5f;            // 0..1  shape of the swell
    bool  dryAtEnd = false;        // append the dry word (the take) right after the riser, like BackVerb
    float takeLevel = 1.f;         // level of that word relative to the riser peak

    // movement
    float pitchRise = 0.f;         // semitones (0..24)
    float pitchCurve = 0.5f;       // 0 = pitch rises early, 1 = pitch rises at the very end
    float hpRise = 0.f;            // 0..1 high-pass cutoff rising (thins the riser as it builds)
    float drive = 0.f;             // 0..1 saturation
    float endFade = 0.f;           // 0..1 fade-out at the end (0 = hard cut at the peak)
    bool  echoOn = false;  float echoMix = 0.4f;
    float sweep = 0.f;             // 0..1 low-pass opening
    float noise = 0.f;             // 0..1 noise riser layer

    bool  tremOn = false;
    double tremRateBeats = 0.25;   // note length in beats
    float tremDepth = 0.5f;
    float tremAccel = 0.f;         // -1..1  + = starts slow and speeds up, - = starts fast and slows down (up to x16)
    float tremWhen = 0.5f;         // 0..1  when the speed change happens (0 = early, 1 = late)
    float lvFadeIn = 0.f, lvFadeOut = 0.f;   // 0..1 fraction of the riser length
    float outPan = 0.f;            // static stereo position of the riser, -1 left .. +1 right
    int   panPat = 0;              // 0 off, 1 L>R, 2 R>L, 3 sway, 4 sway accelerating, 5 sway slowing, 6 random smooth
    float panWidth = 0.7f, panSpeed = 2.f;
    bool  tremExternal = false;    // pump is applied later (live, by the plugin) instead of baked in
    int   tremWave = 0;            // 0 wave, 1 triangle, 2 square, 3 pulse, 4 sidechain
    float tremShape = 0.35f;       // 0 = soft sine wave .. 1 = hard gate

    bool  phaserOn = false;  float phaserMix = 0.5f;
    bool  chorusOn = false;  float chorusMix = 0.5f;

    float lowCutHz = 20.f;
    float levelDb = 0.f;

    // stutter mode
    int    repeats = 8;
    double rateBeats = 0.25;
    float  fadeIn = 0.5f;          // 0..1
    float  pan = 0.5f;             // 0..1
    bool   reverse = false;
    bool   accel = false;          // "x2": repeats speed up
    float  reverbLevel = 0.3f;     // 0..1

    // sequencer family
    float seqDens = 0.55f;         // 0..1 how many steps are played
    int   seqSlices = 8;           // 2..16 pieces the take is cut into
    float seqGate = 0.7f;          // 0..1 note length inside its step
    float seqSwing = 0.f;          // 0..1
    float seqAccel = 0.5f;         // 0..1 how fast repeats speed up / the tape stops
    uint32_t seqSeed = 5;

    // chop + pitch ladder (the classic "vocal repeats while the pitch climbs" build)
    int   chopN = 10;              // number of repeats
    float chopSemis = 12.f;        // total pitch travel in semitones (negative = falling)
    float chopGlide = 0.f;         // 0 = every repeat on one note, 1 = every repeat glides into the next note
    float chopShrink = 0.5f;       // 0 = repeats keep their length, 1 = last repeat is 16x shorter than the first
    int   chopScale = 0;           // 0 free, 1 minor, 2 major, 3 fifths + octaves
    // "juego": everything that makes the ladder less predictable (all 0 = the plain, regular ladder)
    float chopJitter = 0.f;        // uneven timing between repeats
    float chopChaos = 0.f;         // random pitch jumps around the ladder (some octave leaps)
    float chopRatchet = 0.f;       // chance that a repeat splits into a fast 2-3 note burst
    float chopRests = 0.f;         // chance that a repeat is dropped (breathing space)
    float chopSliceVar = 0.f;      // every repeat takes a different part of the word (and some play backwards)
    float chopZig = 0.f;           // pitch zig-zags up/down while still climbing overall

    uint32_t seed = 1;
};

// ----------------------------------------------------------------------------------------------
namespace detail
{
struct Rng
{
    uint32_t s;
    explicit Rng (uint32_t seed) : s (seed ? seed : 1u) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (next() >> 8) * (1.0f / 16777216.0f); }          // 0..1
    float bi() { return uni() * 2.f - 1.f; }                                // -1..1
};

inline float interp (const std::vector<float>& v, double pos)
{
    const long n = (long) v.size();
    if (n < 2 || pos < 0.0) return 0.f;
    long i = (long) pos;
    if (i >= n - 1) return 0.f;
    const float f = (float) (pos - (double) i);
    const float y0 = v[(size_t) (i > 0 ? i - 1 : 0)], y1 = v[(size_t) i];
    const float y2 = v[(size_t) std::min (i + 1, n - 1)], y3 = v[(size_t) std::min (i + 2, n - 1)];
    const float c1 = 0.5f * (y2 - y0);
    const float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
    const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
    return ((c3 * f + c2) * f + c1) * f + y1;
}

inline Buf reversed (const Buf& b)
{
    Buf o = b;
    std::reverse (o.l.begin(), o.l.end());
    std::reverse (o.r.begin(), o.r.end());
    return o;
}

inline void fadeEdges (Buf& b, size_t inN, size_t outN)
{
    const size_t n = b.size();
    inN = std::min (inN, n); outN = std::min (outN, n);
    for (size_t i = 0; i < inN; ++i)
    {
        const float g = (float) i / (float) inN;
        b.l[i] *= g; b.r[i] *= g;
    }
    for (size_t i = 0; i < outN; ++i)
    {
        const float g = (float) i / (float) outN;
        b.l[n - 1 - i] *= g; b.r[n - 1 - i] *= g;
    }
}

inline float peakOf (const Buf& b)
{
    float p = 0.f;
    for (size_t i = 0; i < b.size(); ++i) p = std::max ({ p, std::fabs (b.l[i]), std::fabs (b.r[i]) });
    return p;
}

inline void addInto (Buf& dst, const Buf& src, size_t at, float gain = 1.f)
{
    for (size_t i = 0; i < src.size() && at + i < dst.size(); ++i)
    {
        dst.l[at + i] += src.l[i] * gain;
        dst.r[at + i] += src.r[i] * gain;
    }
}

// ---------------------------------------------------------------- FDN reverb (8 lines, Hadamard)
class FdnReverb
{
public:
    FdnReverb (double sampleRate, float sizeScale, float rt60Sec, float tone01, float width)
        : width_ (width)
    {
        static const double baseMs[8] = { 29.7, 37.1, 41.1, 43.7, 53.1, 59.3, 67.7, 79.9 };
        const double rt = std::max (0.05f, rt60Sec);
        for (int k = 0; k < 8; ++k)
        {
            len_[k] = std::max (16, (int) std::lround (baseMs[k] * 0.001 * sampleRate * sizeScale));
            buf_[k].assign ((size_t) len_[k], 0.f);
            g_[k] = (float) std::pow (10.0, -3.0 * (double) len_[k] / (rt * sampleRate));
        }
        const double fc = std::min (18000.0, 800.0 * std::pow (2.0, 5.0 * (double) std::clamp (tone01, 0.f, 1.f)));
        a_ = (float) std::exp (-6.283185307 * fc / sampleRate);
        const double k = sampleRate / 44100.0;
        const int apLen[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { ap_[i].assign ((size_t) std::max (8, (int) (apLen[i] * k)), 0.f); }
    }

    void process (const std::vector<float>& inL, const std::vector<float>& inR,
                  std::vector<float>& outL, std::vector<float>& outR)
    {
        const size_t n = inL.size();
        outL.assign (n, 0.f); outR.assign (n, 0.f);
        static const float sgnIn[8] = { 1, -1, 1, -1, -1, 1, -1, 1 };
        static const float sL[8] = { 1, -1, 1, -1, 1, -1, 1, -1 };
        static const float sR[8] = { 1, 1, -1, -1, 1, 1, -1, -1 };
        int idx[8] = { 0 }, ai[4] = { 0 };
        float lp[8] = { 0 };
        for (size_t i = 0; i < n; ++i)
        {
            float x = 0.5f * (inL[i] + inR[i]);
            for (int j = 0; j < 4; ++j)
            {
                const float z = ap_[j][(size_t) ai[j]];
                const float y = -0.6f * x + z;
                ap_[j][(size_t) ai[j]] = x + 0.6f * y;
                if (++ai[j] >= (int) ap_[j].size()) ai[j] = 0;
                x = y;
            }
            float v[8], f[8];
            float l = 0.f, r = 0.f;
            for (int k = 0; k < 8; ++k)
            {
                v[k] = buf_[k][(size_t) idx[k]];
                l += v[k] * sL[k]; r += v[k] * sR[k];
                lp[k] = (1.f - a_) * v[k] + a_ * lp[k];
                f[k] = lp[k] * g_[k];
            }
            // 8x8 Walsh-Hadamard
            for (int s = 1; s < 8; s <<= 1)
                for (int j = 0; j < 8; j += s * 2)
                    for (int m = j; m < j + s; ++m) { const float u = f[m], w = f[m + s]; f[m] = u + w; f[m + s] = u - w; }
            for (int k = 0; k < 8; ++k)
            {
                buf_[k][(size_t) idx[k]] = f[k] * 0.35355339f + x * sgnIn[k] * 0.5f;
                if (++idx[k] >= len_[k]) idx[k] = 0;
            }
            l *= 0.35f; r *= 0.35f;
            const float m = 0.5f * (l + r), s = 0.5f * (l - r) * width_;
            outL[i] = m + s; outR[i] = m - s;
        }
    }

private:
    int len_[8] {};
    std::vector<float> buf_[8];
    std::vector<float> ap_[4];
    float g_[8] {};
    float a_ = 0.f, width_ = 1.f;
};

inline Buf reverbWet (const Buf& in, double sr, float sizeScale, float rt60, float tone, float width)
{
    FdnReverb rv (sr, sizeScale, rt60, tone, width);
    Buf o; rv.process (in.l, in.r, o.l, o.r);
    return o;
}

// ---------------------------------------------------------------- filters
struct Svf
{
    float ic1 = 0, ic2 = 0;
    // returns lowpass (lp), bandpass (bp), highpass (hp)
    void run (float x, float g, float k, float& lp, float& bp, float& hp)
    {
        const float a1 = 1.f / (1.f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

inline float svfG (float fc, double sr) { return std::tan (kPi * std::min (fc, 0.45f * (float) sr) / (float) sr); }

inline void highPass (Buf& b, float fc, double sr)
{
    if (fc < 22.f) return;
    for (int pass = 0; pass < 2; ++pass)
    {
        Svf a, c; const float g = svfG (fc, sr);
        for (size_t i = 0; i < b.size(); ++i)
        {
            float lp, bp, hp;
            a.run (b.l[i], g, 1.4142f, lp, bp, hp); b.l[i] = hp;
            c.run (b.r[i], g, 1.4142f, lp, bp, hp); b.r[i] = hp;
        }
    }
}

// ---------------------------------------------------------------- pitch ramp (variable-rate read)
inline double rateAt (double x, float semis, float curve)
{
    return std::pow (2.0, (double) semis * std::pow (x, 0.6 + 2.0 * (double) curve) / 12.0);
}

inline size_t baseLengthFor (size_t outLen, float semis, float curve)
{
    if (semis < 0.01f) return outLen;
    double acc = 0.0; const int steps = 1024;
    for (int i = 0; i < steps; ++i) acc += rateAt ((i + 0.5) / steps, semis, curve);
    return (size_t) std::ceil ((double) outLen * acc / steps) + 8;
}

inline Buf pitchRamp (const Buf& base, size_t outLen, float semis, float curve)
{
    Buf o; o.resize (outLen);
    if (semis < 0.01f)
    {
        for (size_t i = 0; i < outLen && i < base.size(); ++i) { o.l[i] = base.l[i]; o.r[i] = base.r[i]; }
        return o;
    }
    double pos = 0.0;
    for (size_t i = 0; i < outLen; ++i)
    {
        o.l[i] = interp (base.l, pos); o.r[i] = interp (base.r, pos);
        pos += rateAt ((double) i / (double) outLen, semis, curve);
    }
    return o;
}

inline Buf resampleConst (const Buf& in, double rate)
{
    Buf o; o.resize ((size_t) std::max (8.0, std::floor ((double) in.size() / rate)));
    for (size_t i = 0; i < o.size(); ++i) { o.l[i] = interp (in.l, i * rate); o.r[i] = interp (in.r, i * rate); }
    return o;
}

// ---------------------------------------------------------------- generators
// Reverse reverb: reverb of the reversed word, reversed again -> tail swells INTO the word
inline Buf reverseReverb (const Buf& s, size_t L, bool dryAtEnd, const Params& p, double sr, float rt60Scale = 1.f)
{
    Buf src = s;
    if (dryAtEnd && src.size() > L)  // keep the end of the word
    {
        src.l.erase (src.l.begin(), src.l.end() - (long) L); src.r.erase (src.r.begin(), src.r.end() - (long) L);
    }
    const size_t n = src.size();
    const size_t tail = dryAtEnd ? (L > n ? L - n : 0) : L;
    const size_t N = n + tail;
    Buf in = reversed (src);
    in.l.resize (N, 0.f); in.r.resize (N, 0.f);
    const float tailSec = (float) tail / (float) sr;
    const float rt60 = std::max (0.25f, tailSec * (0.35f + 0.65f * p.size) * rt60Scale);
    Buf wet = reverbWet (in, sr, 0.6f + 1.4f * p.size, rt60, p.tone, p.width);
    wet = reversed (wet);
    Buf out; out.resize (L);
    for (size_t i = 0; i < L && i < wet.size(); ++i) { out.l[i] = wet.l[i]; out.r[i] = wet.r[i]; }
    if (dryAtEnd && n > 0)
    {
        const float wp = peakOf (out), dp = peakOf (src);
        const float g = dp > 1e-6f ? std::max (wp, 0.05f) / dp : 0.f;
        addInto (out, src, L - std::min (n, L), g);
    }
    // swell shape
    const float expo = p.build * 1.5f;
    if (expo > 0.01f)
        for (size_t i = 0; i < L; ++i)
        {
            const float g = std::pow ((float) (i + 1) / (float) L, expo);
            out.l[i] *= g; out.r[i] *= g;
        }
    return out;
}

inline Buf genShimmer (const Buf& s, size_t L, const Params& p, double sr)
{
    Buf a = reverseReverb (s, L, false, p, sr);
    Buf up = resampleConst (s, 2.0);                 // octave up copy of the word
    Params q = p; q.build = std::min (1.f, p.build + 0.2f); q.tone = std::min (1.f, p.tone + 0.2f);
    Buf b = reverseReverb (up, L, false, q, sr, 1.1f);
    const float pa = peakOf (a), pb = peakOf (b);
    const float gb = pb > 1e-6f ? 0.55f * pa / pb : 0.f;
    addInto (a, b, 0, gb);
    return a;
}

inline Buf genStutterBuild (const Buf& s, size_t L, const Params& p, double sr)
{
    const double beat = 60.0 / p.bpm * sr;
    Buf out; out.resize (L);
    detail::Rng rng (p.seed);
    double t = 0.0, iv = beat; int i = 0;
    const double ivMin = beat / 8.0;
    while (t < (double) L)
    {
        const double x = t / (double) L;
        const size_t len = (size_t) std::min<double> ((double) s.size(), iv * 0.96);
        Buf hit; hit.resize (len);
        for (size_t k = 0; k < len; ++k) { hit.l[k] = s.l[k]; hit.r[k] = s.r[k]; }
        fadeEdges (hit, 96, 128);
        const float g = 0.12f + 0.88f * std::pow ((float) x, 0.5f + 1.5f * p.build);
        const float pan = (i & 1) ? 0.25f : -0.25f;
        const float gl = g * (1.f - std::max (0.f, pan)), gr = g * (1.f + std::min (0.f, pan));
        for (size_t k = 0; k < len && (size_t) t + k < L; ++k)
        {
            out.l[(size_t) t + k] += hit.l[k] * gl; out.r[(size_t) t + k] += hit.r[k] * gr;
        }
        t += iv; ++i;
        iv = std::max (ivMin, iv * 0.86);
    }
    // wash
    Buf wet = reverbWet (out, sr, 0.6f + 1.0f * p.size, std::max (0.3f, 0.6f + 1.5f * p.size), p.tone, p.width);
    const float po = peakOf (out), pw = peakOf (wet);
    addInto (out, wet, 0, pw > 1e-6f ? 0.4f * po / pw : 0.f);
    return out;
}

inline Buf genGranular (const Buf& s, size_t L, const Params& p, double sr)
{
    detail::Rng rng (p.seed);
    Buf out; out.resize (L);
    const size_t n = s.size();
    double t = 0.0;
    while (t < (double) L)
    {
        const float x = (float) (t / (double) L);
        const double density = 6.0 + 64.0 * std::pow (x, 1.5f);         // grains / second
        size_t glen = (size_t) ((0.14f - 0.09f * x) * (float) sr);
        glen = std::min (glen, n > 64 ? n - 1 : (size_t) 32);
        const size_t maxStart = n > glen + 2 ? n - glen - 2 : 0;
        const size_t start = maxStart ? (size_t) (rng.uni() * (float) maxStart) : 0;
        const bool rev = rng.uni() < 0.5f;
        const float scatter = 0.3f + 2.2f * x;
        const double rate = std::pow (2.0, (double) (rng.bi() * scatter) / 12.0);
        const float pan = rng.bi() * 0.8f;
        const float g = (0.15f + 0.85f * std::pow (x, 0.8f)) * (0.7f + 0.3f * rng.uni());
        const size_t outLen = (size_t) ((double) glen / rate);
        for (size_t k = 0; k < outLen && (size_t) t + k < L; ++k)
        {
            const double rp = (double) k * rate;
            const double pos = (double) start + (rev ? (double) glen - rp : rp);
            const float w = 0.5f - 0.5f * std::cos (kTwoPi * (float) k / (float) outLen);
            out.l[(size_t) t + k] += interp (s.l, pos) * w * g * (1.f - std::max (0.f, pan));
            out.r[(size_t) t + k] += interp (s.r, pos) * w * g * (1.f + std::min (0.f, pan));
        }
        t += sr / density * (0.7 + 0.6 * (double) rng.uni());
    }
    Buf wet = reverbWet (out, sr, 0.6f + 1.2f * p.size, std::max (0.4f, 0.4f + 2.0f * p.size), p.tone, p.width);
    const float po = peakOf (out), pw = peakOf (wet);
    addInto (out, wet, 0, pw > 1e-6f ? 0.5f * po / pw : 0.f);
    return out;
}

inline Buf genTapeRise (const Buf& s, size_t L, const Params& p, double sr)
{
    // loops the reversed word with an accelerating read speed (1x -> 2x), crossfaded wraps, then reverb
    Buf rv = reversed (s);
    const size_t n = rv.size();
    Buf out; out.resize (L);
    double pos = 0.0;
    const size_t xf = std::min<size_t> (n / 4, (size_t) (0.015 * sr));
    for (size_t i = 0; i < L; ++i)
    {
        const double x = (double) i / (double) L;
        const double rate = std::pow (2.0, x);
        const double fn = (double) n;
        const double p0 = std::fmod (pos, fn);
        float l = interp (rv.l, p0), r = interp (rv.r, p0);
        const double toEnd = fn - p0;
        if (xf > 0 && toEnd < (double) xf)
        {
            const float f = (float) (toEnd / (double) xf);       // 1 -> 0 near the wrap
            const double q = (double) xf - toEnd;
            l = l * f + interp (rv.l, q) * (1.f - f);
            r = r * f + interp (rv.r, q) * (1.f - f);
        }
        const float g = 0.25f + 0.75f * std::pow ((float) x, 0.4f + p.build);
        out.l[i] = l * g; out.r[i] = r * g;
        pos += rate;
    }
    Buf wet = reverbWet (out, sr, 0.6f + 1.2f * p.size, std::max (0.4f, 0.5f + 1.8f * p.size), p.tone, p.width);
    const float po = peakOf (out), pw = peakOf (wet);
    addInto (out, wet, 0, pw > 1e-6f ? 0.45f * po / pw : 0.f);
    return out;
}

// ---------------------------------------------------------------- effects
inline void applySweep (Buf& b, float amt, double sr)
{
    if (amt < 0.01f) return;
    Svf a, c; const size_t n = b.size();
    const float f0 = 18000.f * std::pow (350.f / 18000.f, amt);   // start cutoff
    const float f1 = 18000.f;
    for (size_t i = 0; i < n; ++i)
    {
        const float x = (float) i / (float) n;
        const float fc = f0 * std::pow (f1 / f0, std::pow (x, 0.8f));
        const float g = svfG (fc, sr);
        float lp, bp, hp;
        a.run (b.l[i], g, 0.9f, lp, bp, hp); b.l[i] = lp;
        c.run (b.r[i], g, 0.9f, lp, bp, hp); b.r[i] = lp;
    }
}

inline void addNoise (Buf& b, float amt, double sr, uint32_t seed)
{
    if (amt < 0.01f) return;
    detail::Rng rng (seed * 7919u + 3u);
    const float pk = peakOf (b);
    Svf a, c; const size_t n = b.size();
    for (size_t i = 0; i < n; ++i)
    {
        const float x = (float) i / (float) n;
        const float fc = 400.f * std::pow (10000.f / 400.f, x);
        const float g = svfG (fc, sr);
        float lp, bp, hp, bp2;
        const float gain = amt * 0.7f * pk * std::pow (x, 1.7f);
        a.run (rng.bi(), g, 0.35f, lp, bp, hp);
        c.run (rng.bi(), g, 0.35f, lp, bp2, hp);
        b.l[i] += bp * gain; b.r[i] += bp2 * gain;
    }
}

inline void applyPhaser (Buf& b, float mix, double sr)
{
    const size_t n = b.size();
    float zl[6] = {}, zr[6] = {}, fbL = 0, fbR = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = (float) i / (float) sr;
        const float lfoL = 0.5f + 0.5f * std::sin (kTwoPi * 0.35f * t);
        const float lfoR = 0.5f + 0.5f * std::sin (kTwoPi * 0.35f * t + 1.2f);
        auto run = [&] (float x, float lfo, float* z, float& fb)
        {
            const float fc = 300.f * std::pow (3200.f / 300.f, lfo);
            const float tg = std::tan (kPi * fc / (float) sr);
            const float c = (tg - 1.f) / (tg + 1.f);
            float y = x + fb * 0.55f;
            for (int k = 0; k < 6; ++k) { const float o = c * y + z[k]; z[k] = y - c * o; y = o; }
            fb = y;
            return x * (1.f - 0.5f * mix) + y * mix * 0.9f;
        };
        b.l[i] = run (b.l[i], lfoL, zl, fbL);
        b.r[i] = run (b.r[i], lfoR, zr, fbR);
    }
}

inline void applyChorus (Buf& b, float mix, double sr)
{
    const size_t n = b.size();
    const size_t dl = (size_t) (0.03 * sr);
    std::vector<float> bl (dl, 0.f), br (dl, 0.f);
    size_t w = 0;
    for (size_t i = 0; i < n; ++i)
    {
        const float t = (float) i / (float) sr;
        bl[w] = b.l[i]; br[w] = b.r[i];
        auto tap = [&] (const std::vector<float>& v, float rate, float ph)
        {
            const float d = (0.0085f + 0.0035f * std::sin (kTwoPi * rate * t + ph)) * (float) sr;
            float rp = (float) w - d; while (rp < 0) rp += (float) dl;
            const size_t i0 = (size_t) rp % dl, i1 = (i0 + 1) % dl; const float f = rp - std::floor (rp);
            return v[i0] * (1.f - f) + v[i1] * f;
        };
        const float cl = 0.5f * (tap (bl, 0.8f, 0.f) + tap (bl, 1.13f, 2.1f));
        const float cr = 0.5f * (tap (br, 0.93f, 1.0f) + tap (br, 1.31f, 3.4f));
        b.l[i] = b.l[i] * (1.f - 0.4f * mix) + cl * mix * 0.9f;
        b.r[i] = b.r[i] * (1.f - 0.4f * mix) + cr * mix * 0.9f;
        w = (w + 1) % dl;
    }
}

// Pump / wave shape: returns -1..1 (1 = full volume) for phase 0..1. wave: 0 Onda, 1 Triangulo, 2 Cuadrada, 3 Pulso, 4 Sidechain
inline float tremShaped (int wave, double ph, float shape)
{
    float w;
    switch (wave)
    {
        case 1:  w = (float) (4.0 * std::fabs (ph - 0.5) - 1.0); break;
        case 2:  w = ph < 0.5 ? 1.f : -1.f; break;
        case 3:  w = ph < 0.25 ? 1.f : -1.f; break;
        case 4:  w = (float) (2.0 * ph - 1.0); break;
        default: w = std::cos (kTwoPi * (float) ph); break;
    }
    const float k = 0.3f + shape * 8.f;           // shape: 0 = soft .. 1 = hard edges
    return std::tanh (k * w) / std::tanh (k);
}


inline void applyHpRise (Buf& b, float amt, double sr)
{
    if (amt < 0.01f) return;
    Svf a, c; const size_t n = b.size();
    const float f1 = 25.f + amt * 2600.f;
    for (size_t i = 0; i < n; ++i)
    {
        const float x = (float) i / (float) n;
        const float fc = 20.f * std::pow (f1 / 20.f, std::pow (x, 1.4f));
        const float g = svfG (fc, sr);
        float lp, bp, hp;
        a.run (b.l[i], g, 1.2f, lp, bp, hp); b.l[i] = hp;
        c.run (b.r[i], g, 1.2f, lp, bp, hp); b.r[i] = hp;
    }
}

inline void applyDrive (Buf& b, float amt)
{
    if (amt < 0.01f) return;
    const float g = 1.f + amt * 9.f, norm = 1.f / std::tanh (g);
    for (size_t i = 0; i < b.size(); ++i)
    {
        b.l[i] = std::tanh (g * b.l[i]) * norm * (0.55f + 0.45f * (1.f - amt) + 0.3f * amt);
        b.r[i] = std::tanh (g * b.r[i]) * norm * (0.55f + 0.45f * (1.f - amt) + 0.3f * amt);
    }
}

// ping-pong dotted-eighth echo (tempo synced), stays inside the original length
inline void applyEcho (Buf& b, float mix, double bpm, double sr)
{
    if (mix < 0.01f) return;
    const size_t d = std::max<size_t> (64, (size_t) (0.75 * 60.0 / bpm * sr));      // 3/4 beat = dotted 1/8
    const size_t n = b.size();
    std::vector<float> el (n, 0.f), er (n, 0.f);
    for (size_t i = 0; i < n; ++i)
    {
        const float fl = i >= d ? el[i - d] : 0.f, fr = i >= d ? er[i - d] : 0.f;
        // cross-feed -> ping-pong
        el[i] = b.l[i] * 0.0f + (i >= d ? (b.r[i - d] + fr) * 0.5f : 0.f) * 0.9f;
        er[i] = (i >= d ? (b.l[i - d] + fl) * 0.5f : 0.f) * 0.9f;
        (void) fl; (void) fr;
    }
    for (size_t i = 0; i < n; ++i) { b.l[i] += el[i] * mix * 1.2f; b.r[i] += er[i] * mix * 1.2f; }
}

inline void finalize (Buf& b, const Params& p, double sr)
{
    if (b.empty()) return;
    highPass (b, p.lowCutHz, sr);
    {
        const size_t endN = std::max<size_t> ((size_t) (0.002 * sr), (size_t) ((double) p.endFade * 0.35 * sr));
        const size_t n = b.size();
        const size_t m = std::min (endN, n);
        for (size_t i = 0; i < m; ++i)
        {
            const float g = 0.5f - 0.5f * std::cos (kPi * (float) i / (float) m);       // smooth fade-out
            b.l[n - 1 - i] *= g; b.r[n - 1 - i] *= g;
        }
        detail::fadeEdges (b, (size_t) (0.004 * sr), 0);
    }
    const float pk = peakOf (b);
    if (pk > 1e-9f)
    {
        const float g = 0.89f / pk * std::pow (10.f, p.levelDb / 20.f);
        for (size_t i = 0; i < b.size(); ++i)
        {
            for (float* v : { &b.l[i], &b.r[i] })
            {
                float x = *v * g;
                const float ax = std::fabs (x);
                if (ax > 0.95f) x = (x < 0 ? -1.f : 1.f) * (0.95f + 0.05f * std::tanh ((ax - 0.95f) / 0.05f));
                *v = x;
            }
        }
    }
}
} // namespace detail

// ----------------------------------------------------------------------------------------------
inline Buf slice (const Buf& take, size_t a, size_t b)
{
    b = std::min (b, take.size());
    Buf o;
    if (a >= b) return o;
    o.l.assign (take.l.begin() + (long) a, take.l.begin() + (long) b);
    o.r.assign (take.r.begin() + (long) a, take.r.begin() + (long) b);
    return o;
}

inline Buf renderStutter (const Buf& s, const Params& p, double sr)
{
    const double beat = 60.0 / p.bpm * sr;
    const double iv0 = std::max (64.0, p.rateBeats * beat);
    std::vector<double> starts;
    double t = 0.0, iv = iv0;
    const int N = std::clamp (p.repeats, 1, 64);
    for (int i = 0; i < N; ++i) { starts.push_back (t); t += iv; if (p.accel) iv = std::max (beat / 16.0, iv * 0.82); }
    const size_t body = (size_t) t;
    const bool rev = p.reverbLevel > 0.01f;
    const float rt60 = 0.35f + 2.2f * p.size;
    const size_t tail = rev ? (size_t) (rt60 * 0.7f * (float) sr) : 0;
    Buf out; out.resize (body + tail + 8);
    for (int i = 0; i < N; ++i)
    {
        const double a = starts[(size_t) i];
        const double ivl = (i + 1 < N ? starts[(size_t) i + 1] : t) - a;
        const size_t len = std::min<size_t> (s.size(), (size_t) (ivl * 0.985));
        Buf hit = slice (s, 0, len);
        if (p.reverse) hit = detail::reversed (hit);
        detail::fadeEdges (hit, 96, 160);
        const float u = N > 1 ? (float) i / (float) (N - 1) : 1.f;
        const float g = (1.f - p.fadeIn) + p.fadeIn * std::pow (u, 1.3f);
        const float ps = (i & 1) ? 1.f : -1.f;
        const float ang = (0.5f + 0.5f * ps * p.pan) * kPi * 0.5f;
        const float gl = std::cos (ang) * 1.4142f * g, gr = std::sin (ang) * 1.4142f * g;
        for (size_t k = 0; k < hit.size() && (size_t) a + k < out.size(); ++k)
        {
            out.l[(size_t) a + k] += hit.l[k] * gl; out.r[(size_t) a + k] += hit.r[k] * gr;
        }
    }
    if (rev)
    {
        Buf wet = detail::reverbWet (out, sr, 0.6f + 1.2f * p.size, rt60, p.tone, p.width);
        const float po = detail::peakOf (out), pw = detail::peakOf (wet);
        detail::addInto (out, wet, 0, pw > 1e-6f ? p.reverbLevel * 0.9f * po / pw : 0.f);
    }
    return out;
}


// ---------------------------------------------------------------------------------------------- sequencer family
namespace detail
{
inline Buf tileTo (const Buf& s, size_t L)
{
    Buf o; o.resize (L);
    if (s.empty()) return o;
    for (size_t i = 0; i < L; ++i) { o.l[i] = s.l[i % s.size()]; o.r[i] = s.r[i % s.size()]; }
    return o;
}

// one piece of the source, optionally reversed and pitched, cut to maxLen with soft edges, added into dst
inline void putPiece (Buf& dst, const Buf& src, size_t from, size_t n, size_t at, size_t maxLen, float semis, bool rev, float gain, double sr, float pan = 0.f)
{
    if (src.empty() || at >= dst.size()) return;
    from = std::min (from, src.size() - 1);
    n = std::min (n, src.size() - from);
    if (n < 16) return;
    Buf pc = slice (src, from, from + n);
    if (rev) pc = reversed (pc);
    if (std::fabs (semis) > 0.01f) pc = resampleConst (pc, std::pow (2.0, (double) semis / 12.0));
    if (pc.size() > maxLen) { pc.l.resize (maxLen); pc.r.resize (maxLen); }
    fadeEdges (pc, (size_t) (0.0015 * sr), std::max<size_t> ((size_t) (0.003 * sr), std::min<size_t> (pc.size() / 4, (size_t) (0.012 * sr))));
    const float a = (0.5f + 0.5f * pan) * kPi * 0.5f;
    const float gl = std::cos (a) * 1.4142f * gain, gr = std::sin (a) * 1.4142f * gain;
    for (size_t i = 0; i < pc.size() && at + i < dst.size(); ++i) { dst.l[at + i] += pc.l[i] * gl; dst.r[at + i] += pc.r[i] * gr; }
}

inline int quantScale (float semis, int scale)
{
    int st = (int) std::lround (semis);
    if (scale <= 0) return st;
    static const int mnr[] = { 0, 2, 3, 5, 7, 8, 10 };
    int best = st, bd = 99;
    for (int o = -2; o <= 2; ++o) for (int k = 0; k < 7; ++k) { const int c = o * 12 + mnr[k]; if (std::abs (c - st) < bd) { bd = std::abs (c - st); best = c; } }
    return best;
}

struct SeqPattern { int slice[16]; float pitch[16]; int fx[16]; };

// style: 0 trap, 1 four-on-the-floor, 2 syncopated, 3 rolls, 4 melodic, 5 chaos
inline SeqPattern genPattern (int style, float density, int nSlices, uint32_t seed)
{
    SeqPattern pt {};
    Rng r (0x51ED + 7919u * seed + 31u * (uint32_t) style);
    const int n = std::max (1, nSlices);
    int seq = 0;
    for (int i = 0; i < 16; ++i)
    {
        float prob = 0.f;
        switch (style)
        {
            case 0: { static const float w[16] = { 1, .1f, .2f, .7f, .1f, .3f, .6f, .1f, .9f, .1f, .5f, .2f, .3f, .1f, .7f, .3f }; prob = w[i]; break; }
            case 1: prob = (i % 4 == 0) ? 1.f : ((i % 2 == 0) ? 0.35f : 0.12f); break;
            case 2: { static const float w[16] = { 1, .1f, .15f, .9f, .1f, .15f, .8f, .1f, .15f, .8f, .1f, .85f, .1f, .15f, .8f, .2f }; prob = w[i]; break; }
            case 3: prob = i < 8 ? 0.45f : 0.9f; break;
            case 4: prob = 0.75f; break;
            default: prob = 0.8f; break;
        }
        prob = std::clamp (prob * (0.35f + 1.3f * density), 0.f, 1.f);
        if (i == 0) prob = std::max (prob, 0.9f);
        pt.slice[i] = 0;
        if (r.uni() > prob) continue;
        pt.slice[i] = (style <= 1) ? (seq++ % n) + 1 : (int) (r.uni() * (float) n) % n + 1;
        float st = 0.f;
        if (style == 4) { static const float deg[] = { 0, 2, 4, 7, 9, 12, -5, -3, 5 }; st = deg[(int) (r.uni() * 9.f) % 9]; }
        else if (style == 5) st = std::round (r.bi() * 12.f);
        else if (r.uni() < 0.18f) st = r.uni() < 0.5f ? 12.f : -12.f;
        pt.pitch[i] = (float) quantScale (st, style == 4 ? 1 : 0);
        const float fr = r.uni();
        if (style == 3) pt.fx[i] = i >= 8 ? (fr < 0.5f ? 3 : (fr < 0.8f ? 2 : 0)) : (fr < 0.3f ? 2 : 0);
        else if (style == 5) pt.fx[i] = (int) (fr * 5.f) % 5;
        else pt.fx[i] = fr < 0.12f ? 1 : (fr < 0.22f ? 2 : (fr < 0.26f ? 4 : 0));
    }
    return pt;
}

// sixteenth-note pattern player (slices of the take -> beat)
inline Buf seqChops (const Buf& s, size_t L, int style, const Params& p, double sr)
{
    Buf out; out.resize (L);
    const double beat = 60.0 / p.bpm * sr, step = beat * 0.25;
    const int nSl = std::clamp (p.seqSlices, 2, 16);
    const size_t sl = std::max<size_t> (32, s.size() / (size_t) nSl);
    const int steps = (int) std::floor ((double) L / step);
    SeqPattern pt {};
    for (int i = 0; i < steps; ++i)
    {
        if (i % 16 == 0) pt = genPattern (style, p.seqDens, nSl, p.seqSeed + (uint32_t) (i / 16) * 3u);
        const int k = i % 16;
        if (pt.slice[k] == 0) continue;
        const double sw = (i & 1) ? p.seqSwing * 0.5 * step : 0.0;
        const size_t at = (size_t) ((double) i * step + sw);
        const size_t gateLen = std::max<size_t> (64, (size_t) (step * (0.25 + 0.95 * p.seqGate)));
        const size_t from = (size_t) (pt.slice[k] - 1) * sl;
        const int fx = pt.fx[k];
        const float semis = pt.pitch[k] + (fx == 4 ? -12.f : 0.f);
        const float gain = (k % 4 == 0 ? 1.f : 0.85f);
        if (fx == 3)      for (int q = 0; q < 4; ++q) putPiece (out, s, from, sl, at + (size_t) ((double) q * step / 4.0), (size_t) (step / 4.0), semis, false, gain * (0.7f + 0.1f * (float) q), sr);
        else if (fx == 2) for (int q = 0; q < 2; ++q) putPiece (out, s, from, sl, at + (size_t) ((double) q * step / 2.0), (size_t) (step / 2.0), semis, false, gain, sr);
        else              putPiece (out, s, from, sl, at, gateLen, semis, fx == 1, gain, sr);
    }
    return out;
}

// repeated piece whose spacing shrinks (rap hype / snare roll). hitLen limits each piece.
inline Buf seqRepeats (const Buf& s, size_t L, size_t from, size_t pieceLen, double i0, double i1, const Params& p, double sr, bool decay)
{
    Buf out; out.resize (L);
    std::vector<double> pos;
    double t = 0.0;
    int guard = 0;
    for (;;)
    {
        const double u = std::min (1.0, t / (double) L);
        const double iv = i0 * std::pow (i1 / i0, std::pow (u, 0.8 + 1.6 * (1.0 - (double) p.seqAccel)));
        pos.push_back (t); t += std::max (sr * 0.004, iv);
        if (t >= (double) L || ++guard > 4000) break;
    }
    const double stretch = (double) L / t;                      // make the last repeat end exactly on the grid
    const int N = (int) pos.size();
    for (int k = 0; k < N; ++k)
    {
        const double a = pos[(size_t) k] * stretch, b = (k + 1 < N ? pos[(size_t) k + 1] * stretch : (double) L);
        const float u = N > 1 ? (float) k / (float) (N - 1) : 1.f;
        const float semis = p.pitchRise * std::pow (u, 0.6f + 1.4f * p.pitchCurve);
        const float g = 0.45f + 0.55f * u;
        const size_t slot = (size_t) std::max (16.0, (b - a) * (decay ? 0.9 : 0.97));
        putPiece (out, s, from, std::min (pieceLen, slot * 3), (size_t) a, slot, semis, false, g, sr);
    }
    return out;
}

inline Buf genSeq (const Buf& s, Type t, const Params& p, double sr)
{
    const size_t L = (size_t) (std::max (0.05, p.lengthBeats * 60.0 / p.bpm) * sr);
    const double beat = 60.0 / p.bpm * sr;
    Buf out;
    switch (t)
    {
        case Type::HypeRepeat:
        {
            const size_t piece = std::min (s.size(), (size_t) (beat * 0.5));
            out = seqRepeats (s, L, 0, piece, beat * 0.5, beat / 8.0, p, sr, false);
            break;
        }
        case Type::Siren:
        {
            const size_t Lb = baseLengthFor (L, p.pitchRise, p.pitchCurve);
            Buf base = tileTo (s, Lb);
            out = pitchRamp (base, L, p.pitchRise, p.pitchCurve);
            for (size_t i = 0; i < L; ++i) { const float g = 0.4f + 0.6f * (float) i / (float) L; out.l[i] *= g; out.r[i] *= g; }
            break;
        }
        case Type::RandomChops:
        {
            out.resize (L);
            Rng r (0x2468 + p.seqSeed * 977u);
            const int nSl = std::clamp (p.seqSlices, 2, 16);
            const size_t sl = std::max<size_t> (64, s.size() / (size_t) nSl);
            double tpos = 0.0; int k = 0;
            while (tpos < (double) L && k < 3000)
            {
                const double u = tpos / (double) L;
                const double iv = beat * 0.5 * std::pow (0.125, std::pow (u, 0.7 + 1.5 * (1.0 - (double) p.seqAccel)));
                const size_t from = (size_t) (r.uni() * (float) nSl) % (size_t) nSl * sl;
                const float semis = p.pitchRise * (float) std::pow (u, 0.6 + 1.4 * (double) p.pitchCurve);
                putPiece (out, s, from, sl, (size_t) tpos, (size_t) (iv * (0.35 + 0.65 * p.seqGate)), semis, r.uni() < 0.18f, 0.5f + 0.5f * (float) u, sr, r.bi() * 0.5f);
                tpos += iv; ++k;
            }
            break;
        }
        case Type::Roll:
        {   // roll that goes 1/4 -> 1/8 -> 1/16 -> 1/32 -> 1/64
            const size_t piece = std::min (s.size(), (size_t) (sr * 0.3));
            out = seqRepeats (s, L, 0, piece, beat * 0.5, beat / 16.0, p, sr, true);
            break;
        }
        case Type::TapeStop:
        {
            Buf base = tileTo (s, L + 8);
            out.resize (L);
            double pos = 0.0;
            const double k = 0.8 + 2.4 * (double) p.seqAccel;
            const double st = 0.75 * (double) p.seqDens;            // where the brake starts (0 = at the beginning)
            for (size_t i = 0; i < L; ++i)
            {
                const double xx = (double) i / (double) L;
                const double x = xx <= st ? 0.0 : (xx - st) / (1.0 - st);
                double rate = std::pow (1.0 - x, k);
                rate *= 1.0 + 0.05 * (double) p.seqSwing * std::sin (6.2831853 * 5.5 * (double) i / sr) * (x > 0.0 ? 1.0 : 0.3);
                out.l[i] = interp (base.l, pos); out.r[i] = interp (base.r, pos);
                pos += rate;
                const float g = (float) std::pow (1.0 - x, 0.35);
                out.l[i] *= g; out.r[i] *= g;
            }
            break;
        }
        case Type::ChopsTrap:   out = seqChops (s, L, 0, p, sr); break;
        case Type::Chops4x4:    out = seqChops (s, L, 1, p, sr); break;
        case Type::ChopsSync:   out = seqChops (s, L, 2, p, sr); break;
        case Type::VoiceRolls:  out = seqChops (s, L, 3, p, sr); break;
        case Type::VoiceMelody: out = seqChops (s, L, 4, p, sr); break;
        case Type::ChopsChaos:  out = seqChops (s, L, 5, p, sr); break;
        case Type::BeatCuts:
        {   // the loop plays, and at the end of every 2 bars part of it is cut / chopped
            out = tileTo (s, L);
            const double blk = beat * 8.0;
            Rng r (0x777 + p.seqSeed);
            for (double b0 = blk; b0 - blk < (double) L; b0 += blk)
            {
                const double a0 = std::min ((double) L, b0 - beat * (1.0 + 2.0 * (double) p.seqDens)), a1 = std::min ((double) L, b0);
                const double st = beat * 0.25;
                for (double q = a0; q < a1; q += st)
                {
                    const bool mute = r.uni() < 0.35f + 0.5f * p.seqDens;
                    const size_t i0 = (size_t) q, i1 = std::min (L, (size_t) (q + st));
                    const size_t edge = (size_t) (0.002 * sr);
                    for (size_t i = i0; i < i1; ++i)
                    {
                        float g = mute ? 0.f : 1.f;
                        if (i - i0 < edge) g *= mute ? 1.f - (float) (i - i0) / (float) edge : (float) (i - i0) / (float) edge;
                        out.l[i] *= g; out.r[i] *= g;
                    }
                }
            }
            break;
        }
        case Type::BeatStutter:
        {   // loop, then the last beat(s) repeat a tiny slice of the loop (1/8 then 1/16)
            out = tileTo (s, L);
            const double st0 = (double) L - beat * (1.0 + 2.0 * (double) p.seqDens);
            if (st0 > 0.0)
            {
                const size_t from = (size_t) st0 % s.size();
                double tpos = st0; int k = 0;
                for (size_t i = (size_t) st0; i < L; ++i) { out.l[i] = 0.f; out.r[i] = 0.f; }
                while (tpos < (double) L && k < 400)
                {
                    const double u = (tpos - st0) / ((double) L - st0);
                    const double iv = beat * 0.5 * std::pow (0.25, u);
                    putPiece (out, s, from, (size_t) (beat * 0.5), (size_t) tpos, (size_t) (iv * 0.96), 0.f, false, 0.9f, sr);
                    tpos += iv; ++k;
                }
            }
            break;
        }
        case Type::BeatRoll:
        {   // loop for most of it; the last part is a roll (1/8, 1/16, 1/32, 1/64) with rising pitch
            out = tileTo (s, L);
            const double rollLen = beat * (1.0 + 3.0 * (double) p.seqDens);
            const size_t r0 = (size_t) std::max (0.0, (double) L - rollLen);
            Buf tail; tail.resize (L - r0);
            const size_t piece = std::min (s.size(), (size_t) (sr * 0.25));
            Buf rolled = seqRepeats (s, tail.size(), r0 % s.size(), piece, beat * 0.5, beat / 16.0, p, sr, true);
            const size_t edge = (size_t) (0.003 * sr);
            for (size_t i = r0; i < L; ++i)
            {
                const float f = std::min (1.f, (float) (i - r0) / (float) edge);
                out.l[i] = out.l[i] * (1.f - f) + rolled.l[i - r0];
                out.r[i] = out.r[i] * (1.f - f) + rolled.r[i - r0];
            }
            break;
        }
        case Type::ReverseDrop:
        {   // loop, then the last stretch plays backwards and a tiny silence lets the drop land
            out = tileTo (s, L);
            const double revLen = beat * (1.0 + 2.0 * (double) p.seqDens);
            const size_t r0 = (size_t) std::max (0.0, (double) L - revLen), gap = (size_t) (beat * 0.125);
            const size_t n = L - r0;
            Buf seg; seg.resize (n);
            for (size_t i = 0; i < n; ++i) { seg.l[i] = out.l[r0 + n - 1 - i]; seg.r[i] = out.r[r0 + n - 1 - i]; }
            for (size_t i = 0; i < n; ++i)
            {
                float g = 1.f;
                if (i < (size_t) (0.004 * sr)) g = (float) i / (0.004f * (float) sr);
                if (i + gap >= n) g *= 0.f; else if (i + gap + (size_t) (0.01 * sr) >= n) g *= (float) (n - gap - i) / (0.01f * (float) sr);
                out.l[r0 + i] = seg.l[i] * g; out.r[r0 + i] = seg.r[i] * g;
            }
            break;
        }
        default: break;
    }
    // optional tail reverb for the whole family
    if (p.reverbLevel > 0.01f)
    {
        Buf wet = reverbWet (out, sr, 0.6f + 1.0f * p.size, 0.5f + 1.8f * p.size, p.tone, p.width);
        wet.l.resize (out.size()); wet.r.resize (out.size());
        const float po = peakOf (out), pw = peakOf (wet);
        if (pw > 1e-6f) addInto (out, wet, 0, p.reverbLevel * 0.8f * po / pw);
    }
    return out;
}
} // namespace detail

namespace detail
{
// "ACELERAR" for risers: the chosen word is repeated faster and faster before it goes into the riser engine
inline Buf accelSource (const Buf& s, const Params& p, double sr)
{
    (void) p;
    double iv = std::clamp ((double) s.size() * 0.9, 0.12 * sr, 0.7 * sr);
    const double minIv = 0.035 * sr;
    std::vector<double> starts;
    double t = 0.0; int atMin = 0;
    for (int i = 0; i < 40 && atMin < 4; ++i)
    {
        starts.push_back (t); t += iv;
        iv = std::max (minIv, iv * 0.78);
        if (iv <= minIv + 1.0) ++atMin;
    }
    Buf out; out.resize ((size_t) t + 8);
    for (size_t i = 0; i < starts.size(); ++i)
    {
        const double next = i + 1 < starts.size() ? starts[i + 1] : t;
        const size_t len = std::min<size_t> (s.size(), (size_t) ((next - starts[i]) * 0.98));
        Buf hit = slice (s, 0, len);
        fadeEdges (hit, 64, 128);
        const float g = 0.65f + 0.35f * (float) i / (float) std::max<size_t> (1, starts.size() - 1);
        for (size_t k = 0; k < hit.size() && (size_t) starts[i] + k < out.size(); ++k)
        { out.l[(size_t) starts[i] + k] += hit.l[k] * g; out.r[(size_t) starts[i] + k] += hit.r[k] * g; }
    }
    return out;
}
}

namespace detail
{
inline float snapSemis (float x, int scale)
{
    if (scale <= 0) return x;
    static const int mnr[] = { 0, 2, 3, 5, 7, 8, 10 }, mjr[] = { 0, 2, 4, 5, 7, 9, 11 }, fif[] = { 0, 7 };
    const int* t = scale == 1 ? mnr : scale == 2 ? mjr : fif;
    const int n = scale == 3 ? 2 : 7;
    float best = x, bd = 1e9f;
    for (int o = -4; o <= 4; ++o) for (int k = 0; k < n; ++k) { const float c = (float) (o * 12 + t[k]); if (std::fabs (c - x) < bd) { bd = std::fabs (c - x); best = c; } }
    return best;
}

// The classic build: a bit of the word repeats, the repeats get shorter, and the pitch climbs (or falls) with every repeat.
// The "juego" parameters add human / unpredictable variation on top of the regular ladder.
inline Buf genChopRise (const Buf& s, const Params& p, double sr)
{
    const size_t L = (size_t) (std::max (0.05, p.lengthBeats * 60.0 / p.bpm) * sr);
    const int N = std::clamp (p.chopN, 2, 48);
    Rng rng (p.seqSeed * 2654435761u + 17u);
    auto cl = [] (float v) { return std::clamp (v, 0.f, 1.f); };
    const float jit = cl (p.chopJitter), chaos = cl (p.chopChaos), rat = cl (p.chopRatchet), rest = cl (p.chopRests), sv = cl (p.chopSliceVar), zig = cl (p.chopZig);

    // 1) intervals: geometric shrink, then uneven timing, renormalised so the ladder still ends exactly at L
    const double rho = std::pow (2.0, -4.0 * (double) cl (p.chopShrink));
    const double r = std::pow (rho, 1.0 / (double) (N - 1));
    std::vector<double> ivs ((size_t) N);
    double g = 1, sum = 0;
    for (int i = 0; i < N; ++i)
    {
        double w = g * (1.0 + (double) jit * 0.75 * (double) rng.bi());
        ivs[(size_t) i] = std::max (0.05, w);
        sum += ivs[(size_t) i]; g *= r;
    }
    for (auto& v : ivs) v *= (double) L / sum;

    // 2) pitch of every repeat
    const double gam = std::pow (2.0, ((double) p.pitchCurve - 0.5) * 3.0);
    std::vector<float> sem ((size_t) N + 1);
    for (int i = 0; i <= N; ++i)
    {
        const double u = std::min (1.0, (double) i / (double) (N - 1));
        float v = (float) ((double) p.chopSemis * std::pow (u, gam));
        if (i > 0 && i < N)
        {
            v += chaos * 7.f * rng.bi();                                          // wander around the ladder
            if (chaos > 0.45f && rng.uni() < 0.18f * chaos) v += rng.uni() < 0.5f ? 12.f : -12.f;   // occasional octave leap
            v += zig * 5.f * ((i & 1) ? 1.f : -1.f);                              // zig-zag
        }
        sem[(size_t) i] = snapSemis (v, p.chopScale);
    }

    Buf out; out.resize (L);
    auto place = [&] (size_t a0, size_t outLen, float sa, float sb, float gain, int idx, bool rev, size_t srcOff, float u)
    {
        if (outLen < 32 || a0 >= L) return;
        outLen = std::min (outLen, L - a0);
        const double rateMax = std::pow (2.0, (double) std::max (sa, sb) / 12.0);
        const size_t need = std::min<size_t> (s.size(), (size_t) std::ceil ((double) outLen * std::max (1.0, rateMax)) + 8);
        const size_t off = std::min (srcOff, s.size() > need ? s.size() - need : 0);
        Buf src = slice (s, off, off + need);
        if (rev) src = reversed (src);
        Buf hit; hit.resize (outLen);
        double pos = 0; size_t n = 0;
        for (; n < outLen; ++n)
        {
            if (pos >= (double) src.size() - 1.0) break;
            hit.l[n] = interp (src.l, pos); hit.r[n] = interp (src.r, pos);
            const double k = (double) n / (double) outLen;
            pos += std::pow (2.0, ((double) sa + ((double) sb - (double) sa) * (double) p.chopGlide * k) / 12.0);
        }
        hit.l.resize (n); hit.r.resize (n);
        fadeEdges (hit, (size_t) (0.0015 * sr), std::max<size_t> (32, std::min<size_t> (n / 4, (size_t) (0.012 * sr))));
        const float gn = ((1.f - p.fadeIn) + p.fadeIn * std::pow (u, 1.3f)) * gain;
        const float ps = (idx & 1) ? 1.f : -1.f;
        const float ang = (0.5f + 0.5f * ps * p.pan) * kPi * 0.5f;
        const float gl = std::cos (ang) * 1.4142f * gn, gr = std::sin (ang) * 1.4142f * gn;
        for (size_t k = 0; k < n && a0 + k < L; ++k) { out.l[a0 + k] += hit.l[k] * gl; out.r[a0 + k] += hit.r[k] * gr; }
    };

    double at = 0;
    for (int i = 0; i < N; ++i)
    {
        const double iv = ivs[(size_t) i];
        const float u = (float) i / (float) (N - 1);
        const bool protectedHit = i == 0 || i >= N - 2;                           // the start and the last repeats always play
        const bool skip = ! protectedHit && rng.uni() < 0.45f * rest;
        if (! skip)
        {
            const size_t a0 = (size_t) at;
            const bool rev = p.reverse != (sv > 0.55f && rng.uni() < 0.3f * sv);
            const size_t srcOff = sv > 0.f ? (size_t) ((double) sv * (double) rng.uni() * (double) s.size()) : 0;
            const bool ratchet = ! (i == N - 1) && rng.uni() < 0.6f * rat;
            if (ratchet)
            {
                const int k = rng.uni() < 0.6f ? 2 : 3;
                const double sub = iv / (double) k;
                for (int j = 0; j < k; ++j)
                    place (a0 + (size_t) ((double) j * sub), (size_t) (sub * 0.9), sem[(size_t) i] + (float) j * 0.5f * (zig > 0.f ? 1.f : 0.f) * 3.f,
                           sem[(size_t) i], j == 0 ? 1.f : 0.85f, i + j, rev, srcOff, u);
            }
            else
                place (a0, (size_t) (iv * 0.97), sem[(size_t) i], sem[(size_t) i + 1], 1.f, i, rev, srcOff, u);
        }
        at += iv;
    }
    if (p.reverbLevel > 0.01f)
    {
        const float rt60 = 0.35f + 2.2f * p.size;
        Buf wet = reverbWet (out, sr, 0.6f + 1.2f * p.size, rt60, p.tone, p.width);
        const float po = peakOf (out), pw = peakOf (wet);
        if (pw > 1e-6f) addInto (out, wet, 0, p.reverbLevel * 0.8f * po / pw);
        out.l.resize (L); out.r.resize (L);
    }
    return out;
}
}

inline Buf renderRiser (const Buf& s0, const Params& p, double sr)
{
    if (p.type == Type::ChopRise) return detail::genChopRise (s0, p, sr);
    if (isSeqType (p.type)) return detail::genSeq (s0, p.type, p, sr);
    const Buf& s = s0;
    const size_t len = (size_t) (std::max (0.05, p.lengthBeats * 60.0 / p.bpm) * sr);
    const size_t Lb = detail::baseLengthFor (len, p.pitchRise, p.pitchCurve);
    Buf base;
    switch (p.type)
    {
        case Type::ShimmerWash:   base = detail::genShimmer (s, Lb, p, sr); break;
        case Type::StutterBuild:  base = detail::genStutterBuild (s, Lb, p, sr); break;
        case Type::GranularSwell: base = detail::genGranular (s, Lb, p, sr); break;
        case Type::TapeRise:      base = detail::genTapeRise (s, Lb, p, sr); break;
        case Type::GatedPulse:
        case Type::CleanReverse:
        default:                  base = detail::reverseReverb (s, Lb, false, p, sr); break;
    }
    Buf out = detail::pitchRamp (base, len, p.pitchRise, p.pitchCurve);
    return out;
}

struct RenderInfo { size_t takeStart = 0, takeLen = 0; };

// ---- pump (tremolo) as a stateless gain curve, so it can be applied live while previewing and drawn by the UI
struct Pump
{
    bool on = false; int wave = 0; float shape = 0.35f, depth = 0.5f, accel = 0.f, when = 0.5f; double baseHz = 1.0;
    float fadeIn = 0.f, fadeOut = 0.f;
    int panPat = 0; float panWidth = 0.7f, panSpeed = 2.f, pan0 = 0.f;
    float cum[257] {};                 // integral of the speed curve (lets the pump phase be computed per sample, statelessly)
    double endMult = 1.0;
    bool active() const { return on || fadeIn > 0.002f || fadeOut > 0.002f; }
    bool panActive() const { return panPat > 0 || std::fabs (pan0) > 0.01f; }
};

inline Pump pumpOf (const Params& p)
{
    Pump q;
    q.on = p.tremOn; q.wave = p.tremWave; q.shape = p.tremShape; q.depth = p.tremDepth; q.accel = p.tremAccel;
    if (p.mode == Mode::Riser && p.type == Type::GatedPulse && ! p.tremOn) { q.on = true; q.depth = std::max (0.85f, p.tremDepth); q.accel = std::max (0.6f, p.tremAccel); }
    q.baseHz = (p.bpm / 60.0) / std::max (0.03125, p.tremRateBeats);
    q.when = p.tremWhen; q.fadeIn = p.lvFadeIn; q.fadeOut = p.lvFadeOut;
    q.panPat = p.panPat; q.panWidth = p.panWidth; q.panSpeed = p.panSpeed; q.pan0 = p.outPan;
    const double a = (double) q.accel;
    q.cum[0] = 0.f; q.endMult = 1.0;
    if (std::fabs (a) > 1e-4)
    {
        const double R = std::pow (2.0, std::fabs (a) * 4.0), gam = std::pow (2.0, ((double) q.when - 0.5) * 4.0);
        auto rate = [&] (double x) { const double w = std::pow (x, gam); return std::pow (R, a > 0 ? w : 1.0 - w); };
        double acc = 0.0, prev = rate (0.0);
        for (int k = 1; k <= 256; ++k)
        {
            const double r = rate ((double) k / 256.0);
            acc += 0.5 * (prev + r) / 256.0; prev = r;
            q.cum[k] = (float) acc;
        }
        q.endMult = a > 0 ? R : 1.0;
    }
    return q;
}

inline double pumpPhase (const Pump& q, double i, double L, double sr)
{
    if (std::fabs (q.accel) < 1e-4) return q.baseHz * i / sr;
    const double Ls = std::max (1.0, L);
    const double u = std::min (1.0, i / Ls) * 256.0;
    const int k = std::min (255, (int) u);
    const double C = q.cum[k] + (q.cum[k + 1] - q.cum[k]) * (u - k);
    double ph = q.baseHz * (Ls / sr) * C;
    if (i > Ls) ph += q.baseHz * q.endMult * (i - Ls) / sr;
    return ph;
}

// i = sample index inside the riser, L = riser length in samples
inline float pumpGain (const Pump& q, double i, double L, double sr)
{
    float g = 1.f;
    if (q.on)
    {
        const double ph = pumpPhase (q, i, L, sr);
        const float s = detail::tremShaped (q.wave, ph - std::floor (ph), q.shape);
        g = 1.f - q.depth * 0.5f * (1.f - s);
    }
    const double u = std::clamp (i / std::max (1.0, L), 0.0, 1.0);
    auto sm = [] (double x) { x = std::clamp (x, 0.0, 1.0); return (float) (x * x * (3.0 - 2.0 * x)); };
    if (q.fadeIn > 0.002f && u < (double) q.fadeIn) g *= sm (u / (double) q.fadeIn);
    if (q.fadeOut > 0.002f && u > 1.0 - (double) q.fadeOut) g *= sm ((1.0 - u) / (double) q.fadeOut);
    return g;
}

// stereo position of the riser at sample i (-1 left .. +1 right); smooth so it feels like it travels
inline float panPos (const Pump& q, double i, double L)
{
    if (q.panPat <= 0) return std::clamp (q.pan0, -1.f, 1.f);
    const double u = std::clamp (i / std::max (1.0, L), 0.0, 1.0), N = (double) q.panSpeed;
    auto sm = [] (double x) { return x * x * (3.0 - 2.0 * x); };
    double p = 0.0;
    switch (q.panPat)
    {
        case 1: p = -1.0 + 2.0 * sm (u); break;
        case 2: p = 1.0 - 2.0 * sm (u); break;
        case 3: p = std::sin (6.283185307 * N * u); break;
        case 4: p = std::sin (6.283185307 * N * 2.0 * u * u); break;
        case 5: p = std::sin (6.283185307 * N * 2.0 * (1.0 - (1.0 - u) * (1.0 - u))); break;
        default:
        {
            auto h = [] (long k) { const double v = std::sin ((double) k * 12.9898 + 4.1414) * 43758.5453; return 2.0 * (v - std::floor (v)) - 1.0; };
            const double x = u * N * 2.0; const long k = (long) std::floor (x);
            p = h (k) + (h (k + 1) - h (k)) * sm (x - (double) k);
            break;
        }
    }
    return (float) std::clamp (p * (double) q.panWidth + (double) q.pan0, -1.0, 1.0);
}

inline void panGains (float pos, float& gl, float& gr)
{
    const float th = (pos + 1.f) * 0.78539816f;
    gl = 1.41421356f * std::cos (th); gr = 1.41421356f * std::sin (th);
}

inline void applyTremolo (Buf& b, const Params& p, double sr)
{
    const Pump q = pumpOf (p);
    const double L = (double) b.size();
    for (size_t i = 0; i < b.size(); ++i)
    {
        const float g = pumpGain (q, (double) i, L, sr);
        b.l[i] *= g; b.r[i] *= g;
    }
}

// Full pipeline: take + selection -> finished stereo riser / stutter.
// With dryAtEnd the dry word follows the riser immediately (riser length is tempo-synced, so the word lands on the beat).
inline Buf render (const Buf& take, size_t selA, size_t selB, const Params& p, double sr, RenderInfo* info = nullptr)
{
    if (info) *info = {};
    Buf s = slice (take, selA, selB);
    if (s.size() < 256) return {};
    detail::fadeEdges (s, (size_t) (0.004 * sr), (size_t) (0.006 * sr));
    const float sp = detail::peakOf (s);
    if (sp < 1e-6f) return {};
    for (size_t i = 0; i < s.size(); ++i) { s.l[i] /= sp; s.r[i] /= sp; }

    Buf out = (p.mode == Mode::Stutter) ? renderStutter (s, p, sr) : renderRiser (s, p, sr);
    if (out.empty()) return out;

    if (p.mode == Mode::Riser)
    {
        detail::addNoise (out, p.noise, sr, p.seed);
        detail::applySweep (out, p.sweep, sr);
        detail::applyHpRise (out, p.hpRise, sr);
    }
    if (p.phaserOn) detail::applyPhaser (out, p.phaserMix, sr);
    if (p.chorusOn) detail::applyChorus (out, p.chorusMix, sr);
    if (p.echoOn) detail::applyEcho (out, p.echoMix, p.bpm, sr);
    Params q = p;
    if (p.mode == Mode::Riser && p.type == Type::GatedPulse && !p.tremOn)
    {   // the gate is the character of this type
        q.tremOn = true; q.tremDepth = std::max (0.85f, p.tremDepth); q.tremAccel = std::max (0.6f, p.tremAccel);
    }
    if (q.tremOn && ! p.tremExternal) applyTremolo (out, q, sr);
    detail::applyDrive (out, p.drive);

    if (p.mode == Mode::Riser && p.dryAtEnd)
    {
        const float pk = detail::peakOf (out);
        if (pk > 1e-9f) for (size_t i = 0; i < out.size(); ++i) { out.l[i] /= pk; out.r[i] /= pk; }
        Buf w = s;                                              // peak-normalised word
        for (size_t i = 0; i < w.size(); ++i) { w.l[i] *= p.takeLevel; w.r[i] *= p.takeLevel; }
        detail::fadeEdges (out, 0, (size_t) (0.001 * sr));     // tiny fade so the junction never clicks
        const size_t start = out.size();
        out.l.insert (out.l.end(), w.l.begin(), w.l.end());
        out.r.insert (out.r.end(), w.r.begin(), w.r.end());
        if (info) { info->takeStart = start; info->takeLen = w.size(); }
    }
    detail::finalize (out, p, sr);
    return out;
}

// ----------------------------------------------------------------------------------------------
// Voice take analysis: find "words" (continuous voiced regions)
inline std::vector<Seg> detectWords (const Buf& take, double sr)
{
    std::vector<Seg> res;
    const size_t n = take.size();
    if (n < (size_t) (0.05 * sr)) return res;
    const size_t hop = std::max<size_t> (1, (size_t) (0.005 * sr));
    const size_t win = hop * 4;
    std::vector<float> env;
    for (size_t i = 0; i + win <= n; i += hop)
    {
        double e = 0;
        for (size_t k = 0; k < win; ++k) { const float m = 0.5f * (take.l[i + k] + take.r[i + k]); e += (double) m * m; }
        env.push_back ((float) std::sqrt (e / (double) win));
    }
    if (env.empty()) return res;
    std::vector<float> sorted = env; std::sort (sorted.begin(), sorted.end());
    const float peak = sorted[(size_t) ((double) (sorted.size() - 1) * 0.995)];
    if (peak < 1e-4f) return res;
    const float floorv = sorted[(size_t) ((double) (sorted.size() - 1) * 0.10)];
    const float thr = std::max (peak * 0.07f, floorv * 3.f);

    const size_t mergeGap = (size_t) (0.15 / 0.005);
    const size_t minLen = (size_t) (0.06 / 0.005);

    // generic segmenter on env[lo,hi) with a threshold
    auto segment = [&] (size_t lo, size_t hi, float th, size_t gap, size_t minL)
    {
        std::vector<std::pair<size_t, size_t>> out;
        bool on = false; size_t st = 0, lastOn = 0;
        for (size_t i = lo; i < hi; ++i)
        {
            if (env[i] > th) { if (!on) { on = true; st = i; } lastOn = i; }
            else if (on && i - lastOn > gap) { on = false; out.push_back ({ st, lastOn + 1 }); }
        }
        if (on) out.push_back ({ st, lastOn + 1 });
        std::vector<std::pair<size_t, size_t>> f;
        for (auto& s : out) if (s.second - s.first >= minL) f.push_back (s);
        return f;
    };

    auto top = segment (0, env.size(), thr, mergeGap, minLen);
    std::vector<std::pair<size_t, size_t>> fin;
    for (auto& sg : top)
    {
        if ((sg.second - sg.first) * hop > (size_t) (0.9 * sr))     // long phrase: split at dips
        {
            float mx = 0; for (size_t i = sg.first; i < sg.second; ++i) mx = std::max (mx, env[i]);
            auto sub = segment (sg.first, sg.second, std::max (thr, mx * 0.28f), 8, minLen);   // 40 ms gaps
            if (sub.size() > 1) { fin.insert (fin.end(), sub.begin(), sub.end()); continue; }
        }
        fin.push_back (sg);
    }
    for (auto& sg : fin)
    {
        Seg s;
        const size_t pre = (size_t) (0.012 * sr), post = (size_t) (0.025 * sr);
        s.a = sg.first * hop > pre ? sg.first * hop - pre : 0;
        s.b = std::min (n, sg.second * hop + win + post);
        res.push_back (s);
    }
    return res;
}

// Pick the "best" default word: strongest energy, capped so we do not choose an endless phrase
inline Seg pickDefaultWord (const Buf& take, const std::vector<Seg>& words, double sr)
{
    if (words.empty()) return { 0, std::min (take.size(), (size_t) (0.8 * sr)) };
    double best = -1; Seg bs = words[0];
    for (auto& w : words)
    {
        double e = 0;
        const size_t len = std::min<size_t> (w.b - w.a, (size_t) (1.5 * sr));
        for (size_t i = 0; i < len; ++i) { const double m = 0.5 * (take.l[w.a + i] + take.r[w.a + i]); e += m * m; }
        e = std::sqrt (e / (double) std::max<size_t> (1, len)) * std::sqrt ((double) len);
        if (e > best) { best = e; bs = w; }
    }
    return bs;
}
} // namespace irk
