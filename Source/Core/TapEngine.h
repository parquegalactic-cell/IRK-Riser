#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <vector>

// Motor de sonidos (sin dependencias de JUCE): instrumentos con capas por
// velocity y varias variaciones por capa. Los instrumentos pueden ser
// sintetizados (incluidos) o venir de archivos del usuario.
namespace irk
{
constexpr double kPi = 3.14159265358979323846;

class Rng
{
public:
    void     seed (uint32_t v) { s = v ? v : 1u; }
    uint32_t next()            { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float    uniform()         { return (float) (next() >> 8) * (1.0f / 16777216.0f); }
    float    bipolar()         { return uniform() * 2.0f - 1.0f; }
private:
    uint32_t s = 2463534242u;
};

struct Sample
{
    std::vector<float> data;
    double rateScale = 1.0; // frecuencia del archivo / frecuencia del host
};

struct Instrument
{
    static constexpr int kLayers = 3; // suave / medio / fuerte
    std::string name;
    std::vector<Sample> layers[kLayers];
    float layerGain[kLayers] = { 1.0f, 1.0f, 1.0f };
};

struct Bank { std::vector<Instrument> instruments; };

//==============================================================================
// Instrumentos sintetizados
//==============================================================================
inline void finalizeSample (Sample& s, float targetPeak, double sr)
{
    float pk = 0.0f;
    for (float v : s.data) pk = std::max (pk, std::abs (v));
    const float g = pk > 0.0f ? targetPeak / pk : 1.0f;
    for (float& v : s.data) v *= g;
    const int fade = std::min ((int) (0.01 * sr), (int) s.data.size());
    for (int i = 0; i < fade; ++i)
        s.data[s.data.size() - 1 - (size_t) i] *= (float) i / (float) fade;
}

inline Sample allocSample (double sr, double seconds)
{
    Sample s;
    s.data.resize ((size_t) (seconds * sr));
    return s;
}

inline double decayEnv (double t, double tau) { return std::exp (-t / tau); }

inline Sample makeKick (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.65);
    const double f0 = (120.0 + 80.0 * vel) * (1.0 + 0.06 * rng.bipolar());
    const double f1 = 48.0 * (1.0 + 0.08 * rng.bipolar());
    const double pitchTau = 0.025 + 0.010 * rng.uniform();
    const double ampTau   = 0.14 + 0.10 * vel + 0.03 * rng.uniform();
    const double drive    = 1.0 + 2.5 * vel;
    const double click    = 0.15 + 0.35 * vel;
    double phase = 0.0; float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        phase += 2.0 * kPi * (f1 + (f0 - f1) * decayEnv (t, pitchTau)) / sr;
        const float body = (float) (std::sin (phase) * decayEnv (t, ampTau));
        const float n = rng.bipolar(); lp += 0.35f * (n - lp);
        const float c = (n - lp) * (float) decayEnv (t, 0.002);
        s.data[i] = (float) std::tanh (drive * (body + click * c));
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeKick808 (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 1.4);
    const double f1 = 42.0 * (1.0 + 0.04 * rng.bipolar());
    const double f0 = 85.0 * (1.0 + 0.04 * rng.bipolar());
    const double ampTau = 0.45 + 0.25 * vel;
    const double drive  = 1.0 + 1.5 * vel;
    double phase = 0.0; float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        phase += 2.0 * kPi * (f1 + (f0 - f1) * decayEnv (t, 0.07)) / sr;
        const double att = std::min (1.0, t / 0.001);
        const float body = (float) (std::sin (phase) * decayEnv (t, ampTau) * att);
        const float n = rng.bipolar(); lp += 0.3f * (n - lp);
        const float c = (n - lp) * (float) decayEnv (t, 0.002) * (0.05f + 0.10f * vel);
        s.data[i] = (float) std::tanh (drive * (body + c));
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeSnare (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.45);
    const double f = 185.0 * (1.0 + 0.04 * rng.bipolar());
    const double toneTau  = 0.07 + 0.03 * vel;
    const double noiseTau = 0.09 + 0.05 * vel;
    const float noiseAmt = 0.35f + 0.65f * vel;
    double phase = 0.0; float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        phase += 2.0 * kPi * f * (1.0 + 0.3 * decayEnv (t, 0.01)) / sr;
        const float tone = (float) (std::sin (phase) * decayEnv (t, toneTau));
        const float n = rng.bipolar(); lp += 0.25f * (n - lp);
        const float noise = (n - lp) * (float) decayEnv (t, noiseTau);
        s.data[i] = 0.6f * tone + noiseAmt * noise;
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeClap (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.5);
    double starts[4] = { 0.0, 0.009 + 0.003 * rng.uniform(), 0.019 + 0.003 * rng.uniform(), 0.029 };
    const double tailTau = 0.07 + 0.04 * vel;
    float lp1 = 0.0f, lp2 = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        const float n = rng.bipolar();
        lp1 += 0.5f * (n - lp1); lp2 += 0.08f * (n - lp2);
        const float bp = lp1 - lp2; // banda media
        double env = 0.0;
        for (int k = 0; k < 4; ++k) if (t >= starts[k]) env += decayEnv (t - starts[k], 0.003);
        if (t >= 0.03) env += 0.8 * decayEnv (t - 0.03, tailTau);
        s.data[i] = bp * (float) env;
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeConga (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.5);
    const double f1 = 300.0 * (1.0 + 0.05 * rng.bipolar());
    const double decay = 0.10 + 0.04 * vel;
    const float slap = 0.10f + 0.60f * vel * vel;
    double phase = 0.0; float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        phase += 2.0 * kPi * f1 * (1.0 + 0.25 * decayEnv (t, 0.012)) / sr;
        const float body = (float) (std::sin (phase) * decayEnv (t, decay)
                                    + 0.3 * std::sin (2.3 * phase) * decayEnv (t, 0.04));
        const float n = rng.bipolar(); lp += 0.5f * (n - lp);
        s.data[i] = body + (n - lp) * (float) decayEnv (t, 0.006) * slap;
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeBongo (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.3);
    const double f1 = 470.0 * (1.0 + 0.05 * rng.bipolar());
    const double decay = 0.05 + 0.03 * vel;
    const float slap = 0.10f + 0.50f * vel * vel;
    double phase = 0.0; float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        phase += 2.0 * kPi * f1 * (1.0 + 0.2 * decayEnv (t, 0.008)) / sr;
        const float body = (float) (std::sin (phase) * decayEnv (t, decay));
        const float n = rng.bipolar(); lp += 0.5f * (n - lp);
        s.data[i] = body + (n - lp) * (float) decayEnv (t, 0.004) * slap;
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeTom (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.7);
    const double f1 = 100.0 * (1.0 + 0.05 * rng.bipolar());
    const double f0 = f1 * 1.8;
    const double decay = 0.22 + 0.10 * vel;
    const double drive = 1.0 + vel;
    double phase = 0.0; float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        phase += 2.0 * kPi * (f1 + (f0 - f1) * decayEnv (t, 0.04)) / sr;
        const float body = (float) (std::sin (phase) * decayEnv (t, decay));
        const float n = rng.bipolar(); lp += 0.4f * (n - lp);
        const float c = (n - lp) * (float) decayEnv (t, 0.003) * 0.25f;
        s.data[i] = (float) std::tanh (drive * (body + c));
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline Sample makeHat (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.25);
    const double base[6] = { 3150.0, 4410.0, 5230.0, 6300.0, 7450.0, 8800.0 };
    double ph[6]; double fr[6];
    for (int k = 0; k < 6; ++k) { fr[k] = base[k] * (1.0 + 0.03 * rng.bipolar()); ph[k] = 0.0; }
    const double tau = 0.03 + 0.04 * vel;
    float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        float metal = 0.0f;
        for (int k = 0; k < 6; ++k) { ph[k] += 2.0 * kPi * fr[k] / sr; metal += (float) std::sin (ph[k]); }
        const float n = rng.bipolar(); lp += 0.6f * (n - lp);
        s.data[i] = (0.8f * (n - lp) + 0.12f * metal) * (float) decayEnv (t, tau);
    }
    finalizeSample (s, 0.30f + 0.55f * vel, sr);
    return s;
}

inline Sample makeRim (double sr, float vel, Rng& rng)
{
    Sample s = allocSample (sr, 0.15);
    float lp = 0.0f;
    for (size_t i = 0; i < s.data.size(); ++i)
    {
        const double t = (double) i / sr;
        const float a = (float) (std::sin (2.0 * kPi * 1700.0 * t) * decayEnv (t, 0.006));
        const float b = (float) (std::sin (2.0 * kPi * 820.0 * t) * decayEnv (t, 0.012));
        const float n = rng.bipolar(); lp += 0.5f * (n - lp);
        const float c = (n - lp) * (float) decayEnv (t, 0.001);
        s.data[i] = 0.6f * a + 0.5f * b + 0.5f * c;
    }
    finalizeSample (s, 0.35f + 0.60f * vel, sr);
    return s;
}

inline void buildSynthInstruments (Bank& bank, double sr)
{
    using Maker = Sample (*) (double, float, Rng&);
    struct Def { const char* name; Maker fn; };
    static const Def defs[] = {
        { "Kick", makeKick }, { "808 Sub", makeKick808 }, { "Snare", makeSnare },
        { "Clap", makeClap }, { "Conga", makeConga },     { "Bongo", makeBongo },
        { "Tom", makeTom },   { "Hi-Hat", makeHat },      { "Rim", makeRim } };
    const float layerVel[Instrument::kLayers] = { 0.2f, 0.55f, 0.95f };
    constexpr int kVariations = 4;

    Rng rng; rng.seed (12345u);
    for (const auto& d : defs)
    {
        Instrument inst; inst.name = d.name;
        for (int l = 0; l < Instrument::kLayers; ++l)
            for (int v = 0; v < kVariations; ++v)
                inst.layers[l].push_back (d.fn (sr, layerVel[l], rng));
        bank.instruments.push_back (std::move (inst));
    }
}

//==============================================================================
// Instrumentos a partir de archivos del usuario
//==============================================================================
struct LoadedSample
{
    std::string fileName;
    Sample sample;
    float loudness = 0.0f; // pico de los primeros ~50 ms
};

// Reparte los archivos en 3 capas de velocity.
//  1) Si el nombre contiene soft/light, mid/medium o hard/loud, se usa eso.
//  2) Si no, se ordenan por volumen y se reparten en tercios.
//  3) Las capas que quedan vacías se rellenan con la más cercana, más bajas de volumen.
inline Instrument buildInstrumentFromSamples (const std::string& name, std::vector<LoadedSample> files)
{
    Instrument inst; inst.name = name;
    if (files.empty()) return inst;

    const float kFill[Instrument::kLayers] = { 0.55f, 0.80f, 1.0f };
    auto lower = [] (std::string s) { for (auto& c : s) c = (char) std::tolower ((unsigned char) c); return s; };
    auto has = [] (const std::string& s, std::initializer_list<const char*> keys)
    {
        for (auto k : keys) if (s.find (k) != std::string::npos) return true;
        return false;
    };

    std::vector<int> layerOf (files.size(), 1);
    if (files.size() == 1)
    {
        for (int l = 0; l < Instrument::kLayers; ++l) { inst.layers[l].push_back (files[0].sample); inst.layerGain[l] = kFill[l]; }
        return inst;
    }

    bool anyKeyword = false;
    for (size_t i = 0; i < files.size(); ++i)
    {
        const auto n = lower (files[i].fileName);
        if      (has (n, { "soft", "light" }))  { layerOf[i] = 0; anyKeyword = true; }
        else if (has (n, { "mid", "medium" }))  { layerOf[i] = 1; anyKeyword = true; }
        else if (has (n, { "hard", "loud" }))   { layerOf[i] = 2; anyKeyword = true; }
    }

    if (! anyKeyword)
    {
        std::vector<size_t> idx (files.size());
        for (size_t i = 0; i < idx.size(); ++i) idx[i] = i;
        std::stable_sort (idx.begin(), idx.end(), [&] (size_t a, size_t b) { return files[a].loudness < files[b].loudness; });
        const size_t N = idx.size();
        for (size_t r = 0; r < N; ++r)
            layerOf[idx[r]] = N >= 3 ? (int) std::min<size_t> (2, r * 3 / N) : (r == 0 ? 0 : 2);
    }

    for (size_t i = 0; i < files.size(); ++i)
        inst.layers[layerOf[i]].push_back (std::move (files[i].sample));

    for (int l = 0; l < Instrument::kLayers; ++l)
    {
        if (! inst.layers[l].empty()) continue;
        for (int d = 1; d < Instrument::kLayers && inst.layers[l].empty(); ++d)
        {
            for (int k : { l - d, l + d })
                if (k >= 0 && k < Instrument::kLayers && ! inst.layers[k].empty() && inst.layers[l].empty())
                    inst.layers[l] = inst.layers[k];
        }
        inst.layerGain[l] = kFill[l];
    }
    return inst;
}

//==============================================================================
// Motor de reproducción
//==============================================================================
class TapEngine
{
public:
    static constexpr int kMaxVoices = 16;

    void prepare (double sr) { sampleRate = sr; rng.seed (777u); }

    // Se llama desde el hilo de audio cuando cambia el banco de sonidos.
    void setBank (const Bank* b)
    {
        bank = b;
        for (auto& v : voices) v = Voice();
        order = 0;
        lastVariation.assign (bank ? bank->instruments.size() * Instrument::kLayers : 0, -1);
    }

    void trigger (int instrument, float velocity)
    {
        if (bank == nullptr || bank->instruments.empty()) return;
        instrument = std::clamp (instrument, 0, (int) bank->instruments.size() - 1);
        const auto& inst = bank->instruments[(size_t) instrument];

        const int layer = velocity < 0.34f ? 0 : (velocity < 0.67f ? 1 : 2);
        const auto& vars = inst.layers[layer];
        const int count = (int) vars.size();
        if (count == 0) return;

        int& last = lastVariation[(size_t) instrument * Instrument::kLayers + (size_t) layer];
        int idx = 0;
        if (count > 1)
            idx = last < 0 ? (int) (rng.next() % (uint32_t) count)
                           : (last + 1 + (int) (rng.next() % (uint32_t) (count - 1))) % count; // nunca repite
        last = idx;

        const float lo = layer == 0 ? 0.0f : (layer == 1 ? 0.34f : 0.67f);
        const float hi = layer == 0 ? 0.34f : (layer == 1 ? 0.67f : 1.0f);
        const float t  = std::clamp ((velocity - lo) / (hi - lo), 0.0f, 1.0f);
        const float gain = (0.85f + 0.30f * t) * (1.0f + 0.06f * rng.bipolar()) * inst.layerGain[layer];

        const auto& smp = vars[(size_t) idx];
        const double rate = smp.rateScale * (1.0 + 0.015 * (double) rng.bipolar());
        startVoice (smp.data.data(), (int) smp.data.size(), rate, gain);
    }

    float render()
    {
        float sum = 0.0f;
        for (auto& v : voices)
        {
            if (! v.active) continue;
            const int i = (int) v.pos;
            const float fr = (float) (v.pos - i);
            const float a = v.data[i];
            const float b = (i + 1 < v.length) ? v.data[i + 1] : 0.0f;
            sum += (a + (b - a) * fr) * v.gain;
            v.pos += v.rate;
            if (v.pos >= (double) (v.length - 1)) v.active = false;
        }
        return softClip (sum);
    }

private:
    static float softClip (float x)
    {
        const float a = std::abs (x);
        if (a <= 0.8f) return x;
        const float y = 0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f);
        return x < 0.0f ? -y : y;
    }

    struct Voice
    {
        const float* data = nullptr;
        int length = 0;
        double pos = 0.0, rate = 1.0;
        float gain = 0.0f;
        bool active = false;
        uint64_t order = 0;
    };

    void startVoice (const float* d, int len, double rate, float gain)
    {
        if (len < 2) return;
        Voice* target = nullptr;
        for (auto& v : voices) if (! v.active) { target = &v; break; }
        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices) if (v.order < target->order) target = &v;
        }
        target->data = d; target->length = len; target->pos = 0.0;
        target->rate = rate; target->gain = gain; target->active = true;
        target->order = ++order;
    }

    double sampleRate = 44100.0;
    Rng rng;
    const Bank* bank = nullptr;
    std::vector<int> lastVariation;
    Voice voices[kMaxVoices];
    uint64_t order = 0;
};
} // namespace irk
