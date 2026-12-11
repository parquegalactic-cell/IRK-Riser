#include "../Source/Core/HitDetector.h"
#include "../Source/Core/TapEngine.h"
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { std::printf ("FALLO: %s\n", msg); ++fails; } } while (0)

int main()
{
    const double sr = 48000.0;

    // 1) Banco sintetizado: todos los instrumentos suenan, sin NaN, sin pasarse de 1.0
    auto t0 = std::chrono::steady_clock::now();
    irk::Bank bank; irk::buildSynthInstruments (bank, sr);
    auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("banco sintetizado: %zu instrumentos en %.0f ms\n", bank.instruments.size(), ms);
    CHECK (bank.instruments.size() == 9, "9 instrumentos");

    irk::TapEngine eng; eng.prepare (sr); eng.setBank (&bank);
    for (size_t k = 0; k < bank.instruments.size(); ++k)
        for (float v : { 0.1f, 0.5f, 0.95f })
        {
            eng.trigger ((int) k, v);
            float pk = 0; bool bad = false;
            for (int i = 0; i < (int) (sr * 1.6); ++i) { float o = eng.render(); if (! std::isfinite (o)) bad = true; pk = std::max (pk, std::abs (o)); }
            std::printf ("  %-8s vel %.2f  pico %.2f\n", bank.instruments[k].name.c_str(), v, pk);
            CHECK (! bad && pk > 0.05f && pk <= 1.0f, "instrumento con salida valida");
        }

    // 2) Detector: 12 golpes con fuerzas variadas, velocity monotona
    irk::HitDetector det; det.prepare (sr); det.setParams (-30.f, 60.f, 0.f, 0.3f);
    const int N = (int) (sr * 3.5);
    std::vector<float> in ((size_t) N, 0.0f);
    std::mt19937 g (1); std::uniform_real_distribution<float> u (-1.f, 1.f);
    const float amps[] = { 0.05f, 0.15f, 0.5f, 0.9f, 0.3f, 0.7f, 0.1f, 0.6f, 0.95f, 0.2f, 0.45f, 0.8f };
    for (int i = 0; i < N; ++i) in[(size_t) i] = 0.002f * u (g);
    for (int k = 0; k < 12; ++k)
    {
        int start = (int) (sr * (0.2 + 0.25 * k));
        for (int i = 0; i < (int) (sr * 0.08); ++i)
            in[(size_t) (start + i)] += amps[k] * std::exp (-i / (0.01 * sr)) * std::sin (2 * 3.14159f * 150.f * i / (float) sr);
    }
    int hits = 0; std::vector<float> vels;
    for (int i = 0; i < N; ++i) { float v; if (det.process (in[(size_t) i], v)) { ++hits; vels.push_back (v); eng.trigger (hits % 9, v); } eng.render(); }
    std::printf ("golpes detectados: %d (esperados 12)\n", hits);
    CHECK (hits == 12, "12 golpes");
    for (size_t i = 0; i < vels.size(); ++i)
        for (size_t j = 0; j < vels.size(); ++j)
            if (amps[i] > amps[j] + 0.05f) CHECK (vels[i] >= vels[j], "velocity monotona");

    // 3) Reparto de capas de samples de usuario
    auto mk = [] (const char* n, float loud) { irk::LoadedSample s; s.fileName = n; s.loudness = loud; s.sample.data.assign (100, 0.1f); return s; };
    {   auto i1 = irk::buildInstrumentFromSamples ("uno", { mk ("a.wav", 0.5f) });
        CHECK (i1.layers[0].size() == 1 && i1.layers[1].size() == 1 && i1.layers[2].size() == 1, "1 archivo -> 3 capas");
        CHECK (i1.layerGain[0] < i1.layerGain[1] && i1.layerGain[1] < i1.layerGain[2], "1 archivo: ganancias crecientes"); }
    {   auto i6 = irk::buildInstrumentFromSamples ("seis", { mk ("a", .1f), mk ("b", .9f), mk ("c", .5f), mk ("d", .2f), mk ("e", .8f), mk ("f", .4f) });
        CHECK (i6.layers[0].size() == 2 && i6.layers[1].size() == 2 && i6.layers[2].size() == 2, "6 archivos -> 2/2/2");
        CHECK (i6.layerGain[0] == 1.0f && i6.layerGain[2] == 1.0f, "capas reales sin ganancia extra"); }
    {   auto ik = irk::buildInstrumentFromSamples ("kw", { mk ("kick_SOFT_1.wav", .9f), mk ("kick_hard_1.wav", .1f), mk ("kick_hard_2.wav", .1f) });
        CHECK (ik.layers[0].size() == 1 && ik.layers[2].size() == 2, "palabras clave mandan sobre el volumen");
        CHECK (ik.layers[1].size() == 1 && ik.layerGain[1] < 1.0f, "capa media vacia se rellena"); }
    {   auto i2 = irk::buildInstrumentFromSamples ("dos", { mk ("a", .2f), mk ("b", .8f) });
        CHECK (i2.layers[0].size() == 1 && i2.layers[2].size() == 1 && i2.layers[1].size() == 1, "2 archivos: capa media rellena"); }

    std::printf (fails == 0 ? "OK\n" : "HAY FALLOS\n");
    return fails == 0 ? 0 : 1;
}
