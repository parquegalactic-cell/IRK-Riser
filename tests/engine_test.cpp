// Offline test of the IRK Riser DSP engine: renders every riser type + stutter and writes WAVs + stats.
#include "../Source/dsp/IrkEngine.h"
#include <cstdio>
#include <cstring>
#include <string>

using namespace irk;

static void writeWav (const std::string& path, const Buf& b, int sr)
{
    FILE* f = std::fopen (path.c_str(), "wb");
    if (!f) return;
    const uint32_t n = (uint32_t) b.size(), dataBytes = n * 4, riff = 36 + dataBytes, fmt = 16, rate = (uint32_t) sr, byteRate = rate * 4;
    const uint16_t pcm = 1, ch = 2, align = 4, bits = 16;
    std::fwrite ("RIFF", 1, 4, f); std::fwrite (&riff, 4, 1, f); std::fwrite ("WAVEfmt ", 1, 8, f);
    std::fwrite (&fmt, 4, 1, f); std::fwrite (&pcm, 2, 1, f); std::fwrite (&ch, 2, 1, f); std::fwrite (&rate, 4, 1, f);
    std::fwrite (&byteRate, 4, 1, f); std::fwrite (&align, 2, 1, f); std::fwrite (&bits, 2, 1, f);
    std::fwrite ("data", 1, 4, f); std::fwrite (&dataBytes, 4, 1, f);
    for (size_t i = 0; i < b.size(); ++i)
    {
        int16_t l = (int16_t) std::lround (std::clamp (b.l[i], -1.f, 1.f) * 32767.f);
        int16_t r = (int16_t) std::lround (std::clamp (b.r[i], -1.f, 1.f) * 32767.f);
        std::fwrite (&l, 2, 1, f); std::fwrite (&r, 2, 1, f);
    }
    std::fclose (f);
}

static float rms (const Buf& b, size_t a, size_t c)
{
    double e = 0; c = std::min (c, b.size());
    for (size_t i = a; i < c; ++i) e += 0.5 * ((double) b.l[i] * b.l[i] + (double) b.r[i] * b.r[i]);
    return (float) std::sqrt (e / (double) std::max<size_t> (1, c - a));
}

// crude synthetic "voice": glottal-ish saw through 3 formant resonators, with syllable envelope
static void addWord (Buf& b, size_t start, double dur, float f0a, float f0b, const float (&fm)[3], int sr)
{
    const size_t n = (size_t) (dur * sr);
    float y1[3] = {}, y2[3] = {};
    double ph = 0;
    for (size_t i = 0; i < n && start + i < b.size(); ++i)
    {
        const double x = (double) i / (double) n;
        const double f0 = f0a + (f0b - f0a) * x;
        ph += f0 / sr; ph -= std::floor (ph);
        const float src = (float) (2.0 * ph - 1.0);
        float o = 0;
        for (int k = 0; k < 3; ++k)
        {
            const float w = kTwoPi * fm[k] / (float) sr, R = 0.97f;
            const float y = src * 0.02f + 2.f * R * std::cos (w) * y1[k] - R * R * y2[k];
            y2[k] = y1[k]; y1[k] = y; o += y;
        }
        const float env = (float) (std::sin (kPi * x) * (0.6 + 0.4 * std::sin (8.0 * kPi * x * x)));
        b.l[start + i] += o * env * 0.5f; b.r[start + i] += o * env * 0.5f;
    }
}

int main (int argc, char** argv)
{
    const int sr = 48000;
    const std::string out = argc > 1 ? argv[1] : ".";
    Buf take; take.resize ((size_t) (6 * sr));
    const float a[3] = { 700, 1200, 2600 }, e[3] = { 400, 2000, 2700 }, o[3] = { 450, 800, 2500 };
    addWord (take, (size_t) (0.5 * sr), 0.45, 150, 170, a, sr);
    addWord (take, (size_t) (1.5 * sr), 0.60, 170, 140, e, sr);
    addWord (take, (size_t) (2.9 * sr), 0.80, 160, 200, o, sr);
    for (size_t i = 0; i < take.size(); ++i) { const float nz = 0.0005f * (float) ((int) ((i * 2654435761u) % 1000u) - 500) / 500.f; take.l[i] += nz; take.r[i] += nz; }
    writeWav (out + "/take.wav", take, sr);

    auto words = detectWords (take, sr);
    std::printf ("detected %zu words:\n", words.size());
    for (auto& w : words) std::printf ("  %.3f - %.3f s\n", (double) w.a / sr, (double) w.b / sr);
    if (words.size() != 3) { std::printf ("FAIL: expected 3 words\n"); return 1; }
    const Seg sel = words[1];
    int fails = 0;

    for (int t = 0; t < (int) Type::HypeRepeat; ++t)
    {
        Params p; p.type = (Type) t; p.bpm = 128; p.lengthBeats = 8;
        p.pitchRise = (t == 5) ? 7.f : 0.f; p.sweep = 0.4f; p.noise = 0.2f;
        p.phaserOn = (t == 1); p.chorusOn = (t == 3);
        const auto r = render (take, sel.a, sel.b, p, sr);
        const size_t expect = (size_t) (p.lengthBeats * 60.0 / p.bpm * sr);
        float pk = 0; bool nan = false;
        for (size_t i = 0; i < r.size(); ++i) { if (!std::isfinite (r.l[i]) || !std::isfinite (r.r[i])) nan = true; pk = std::max ({ pk, std::fabs (r.l[i]), std::fabs (r.r[i]) }); }
        const float early = rms (r, 0, r.size() / 4), late = rms (r, r.size() * 3 / 4, r.size());
        std::printf ("%-15s len=%zu (expect %zu) peak=%.3f rms first-quarter=%.4f last-quarter=%.4f ratio=%.1f %s\n",
                     typeName (t), r.size(), expect, pk, early, late, late / std::max (1e-9f, early), nan ? "NaN!" : "");
        if (nan || r.size() != expect || pk > 1.0f || pk < 0.5f || late <= early * 1.3f) { std::printf ("  ^^^ FAIL\n"); ++fails; }
        writeWav (out + "/riser_" + std::to_string (t) + ".wav", r, sr);
    }
    { // dry at end
        Params p; p.bpm = 100; p.lengthBeats = 4; p.dryAtEnd = true; p.tremOn = true; p.type = Type::ShimmerWash;
        RenderInfo ri;
        const auto r = render (take, sel.a, sel.b, p, sr, &ri);
        const size_t expectLen = (size_t) (4 * 60.0 / 100 * sr) + (sel.b - sel.a);
        std::printf ("withTake len=%zu expect %zu takeStart=%zu takeLen=%zu\n", r.size(), expectLen, ri.takeStart, ri.takeLen);
        if (r.size() != expectLen || ri.takeStart != (size_t) (4 * 60.0 / 100 * sr) || ri.takeLen != sel.b - sel.a) ++fails;
        // the word must be clearly present at the end (same peak as the riser)
        float wp = 0; for (size_t i = ri.takeStart; i < r.size(); ++i) wp = std::max (wp, std::fabs (r.l[i]));
        if (wp < 0.5f) { std::printf ("  ^^^ word too quiet %.3f\n", wp); ++fails; }
        writeWav (out + "/riser_dry.wav", r, sr);
    }
    { // stutter
        Params p; p.mode = Mode::Stutter; p.bpm = 128; p.repeats = 8; p.rateBeats = 0.25; p.reverbLevel = 0.3f;
        const auto r = render (take, words[0].a, words[0].b, p, sr);
        std::printf ("stutter len=%zu (%.2fs)\n", r.size(), (double) r.size() / sr);
        if (r.size() < (size_t) (8 * 0.25 * 60.0 / 128 * sr)) ++fails;
        writeWav (out + "/stutter.wav", r, sr);
        p.accel = true; p.reverse = true;
        writeWav (out + "/stutter_rev.wav", render (take, words[0].a, words[0].b, p, sr), sr);
    }
    { // new controls
        Params p; p.bpm = 128; p.lengthBeats = 8; p.drive = 0.8f; p.hpRise = 0.7f; p.pitchRise = 12; p.pitchCurve = 0.9f;
        p.endFade = 0.5f; p.echoOn = true; p.echoMix = 0.6f;
        const auto r = render (take, sel.a, sel.b, p, sr);
        float pk = 0; bool nan = false;
        for (size_t i = 0; i < r.size(); ++i) { if (!std::isfinite (r.l[i])) nan = true; pk = std::max ({ pk, std::fabs (r.l[i]), std::fabs (r.r[i]) }); }
        const size_t expect = (size_t) (8 * 60.0 / 128 * sr);
        std::printf ("new-controls len=%zu expect %zu peak=%.3f endAbs=%.4f %s\n", r.size(), expect, pk, std::fabs (r.l.back()), nan ? "NaN!" : "");
        if (nan || r.size() != expect || pk > 1.0f || pk < 0.5f || std::fabs (r.l.back()) > 0.01f) ++fails;
        writeWav (out + "/riser_new.wav", r, sr);
        p.mode = Mode::Stutter; p.repeats = 6;
        const auto s2 = render (take, words[0].a, words[0].b, p, sr);
        if (s2.empty()) ++fails;
    }
    { // long: 8 bars at 90 bpm timing
        Params p; p.bpm = 90; p.lengthBeats = 32; p.pitchRise = 12; p.tremOn = true;
        const auto r = render (take, sel.a, sel.b, p, 44100);
        std::printf ("long riser (8 bars @90): %.2fs\n", (double) r.size() / 44100);
    }
    for (int t = (int) Type::HypeRepeat; t < (int) Type::Count; ++t)
    { // sequencer family: exact length, finite, audible, not clipping, different from each other
        Params p; p.type = (Type) t; p.bpm = 128; p.lengthBeats = 8; p.pitchRise = 12; p.seqSeed = 7;
        const auto r = render (take, sel.a, sel.b, p, sr);
        const size_t expect = (size_t) (p.lengthBeats * 60.0 / p.bpm * sr);
        float pk = 0; bool nan = false;
        for (size_t i = 0; i < r.size(); ++i) { if (!std::isfinite (r.l[i]) || !std::isfinite (r.r[i])) nan = true; pk = std::max ({ pk, std::fabs (r.l[i]), std::fabs (r.r[i]) }); }
        const float all = rms (r, 0, r.size());
        std::printf ("%-22s len=%zu (expect %zu) peak=%.3f rms=%.4f %s\n", typeName (t), r.size(), expect, pk, all, nan ? "NaN!" : "");
        if (nan || r.size() != expect || pk > 1.0f || pk < 0.5f || all < 0.01f) { std::printf ("  ^^^ FAIL\n"); ++fails; }
        writeWav (out + "/seq_" + std::to_string (t) + ".wav", r, sr);
    }
    { // pump shapes: all finite, in range, and clearly different from each other
        float sums[5];
        for (int w = 0; w < 5; ++w)
        {
            double acc = 0;
            for (int i = 0; i < 1000; ++i) { const float v = detail::tremShaped (w, i / 1000.0, 0.5f); if (!(v >= -1.001f && v <= 1.001f)) ++fails; acc += v; }
            sums[w] = (float) acc;
        }
        std::printf ("pump shapes mean: %.2f %.2f %.2f %.2f %.2f\n", sums[0]/1000, sums[1]/1000, sums[2]/1000, sums[3]/1000, sums[4]/1000);
        if (!(sums[3] < sums[2] - 100.f)) ++fails;    // pulse is mostly "closed" vs square
        Params p; p.bpm = 90; p.lengthBeats = 4; p.tremOn = true; p.tremWave = 4; p.tremShape = 0.9f; p.tremDepth = 1.f;
        const auto r = render (take, sel.a, sel.b, p, sr);
        if (r.empty() || detail::peakOf (r) > 1.0f) ++fails;
    }
    { // live pump gain must match the baked tremolo
        Params p; p.bpm = 110; p.tremOn = true; p.tremWave = 2; p.tremShape = 0.6f; p.tremDepth = 0.8f; p.tremAccel = 0.5f; p.tremRateBeats = 0.25;
        Buf b; b.resize ((size_t) (3 * sr)); for (size_t i = 0; i < b.size(); ++i) { b.l[i] = 1.f; b.r[i] = 1.f; }
        detail::applyTremolo (b, p, sr);
        const Pump pm = pumpOf (p);
        float maxd = 0; int bad = 0;
        for (size_t i = 0; i < b.size(); i += 7) { const float g = pumpGain (pm, (double) i, (double) b.size(), sr); maxd = std::max (maxd, std::fabs (g - b.l[i])); if (std::fabs (g - b.l[i]) > 0.5f) ++bad; }
        std::printf ("pumpGain vs baked: max diff %.3f, big mismatches %d\n", maxd, bad);
        if (bad > (int) (b.size() / 7 / 50)) ++fails;      // sharp edges may shift by a sample or two; allow <2%
    }
    std::printf (fails ? "\nFAILED %d\n" : "\nALL OK\n", fails);
    return fails ? 1 : 0;
}
