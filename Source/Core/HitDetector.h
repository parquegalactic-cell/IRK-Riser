#pragma once
#include <algorithm>
#include <cmath>

// Detector de golpes en tiempo real (sin dependencias de JUCE).
// Entrada: audio mono (micrófono). Salida: "hubo golpe" + velocity 0..1.
namespace irk
{
class HitDetector
{
public:
    void prepare (double sr)
    {
        sampleRate  = sr;
        hpCoef      = (float) std::exp (-2.0 * 3.14159265358979323846 * 60.0 / sr); // pasa-altos 60 Hz
        releaseCoef = (float) std::exp (-1.0 / (0.005 * sr));                        // seguidor, 5 ms
        peakWindow  = std::max (1, (int) (0.003 * sr));                              // ventana de velocity, 3 ms
        setParams (-30.0f, 60.0f, 0.0f, 0.0f);
        reset();
    }

    void setParams (float thresholdDb, float holdMs, float leveling, float curve)
    {
        thrDb       = thresholdDb;
        threshold   = std::pow (10.0f, thresholdDb / 20.0f);
        holdSamples = std::max (1, (int) (holdMs * 0.001 * sampleRate));
        levelAmt    = std::clamp (leveling, 0.0f, 1.0f);
        curveExp    = std::pow (2.0f, std::clamp (curve, -1.0f, 1.0f)); // 0.5 .. 2
    }

    void reset()
    {
        hpX = hpY = env = peak = 0.0f;
        counter = 0;
        state = State::Armed;
    }

    // Devuelve true en el instante en que se confirma un golpe.
    bool process (float x, float& velocity)
    {
        const float y = hpCoef * (hpY + x - hpX);
        hpX = x;
        hpY = y;
        const float r = std::abs (y);
        env = std::max (r, env * releaseCoef);

        switch (state)
        {
            case State::Armed:
                if (env > threshold) { state = State::Measuring; peak = r; counter = peakWindow; }
                break;

            case State::Measuring:
                peak = std::max (peak, r);
                if (--counter <= 0)
                {
                    velocity = computeVelocity (peak);
                    state    = State::Holding;
                    counter  = holdSamples;
                    return true;
                }
                break;

            case State::Holding:
                if (--counter <= 0) state = State::Waiting;
                break;

            case State::Waiting:
                if (env < threshold * 0.5f) state = State::Armed;
                break;
        }
        return false;
    }

private:
    enum class State { Armed, Measuring, Holding, Waiting };

    float computeVelocity (float p) const
    {
        const float peakDb = 20.0f * std::log10 (std::max (p, 1.0e-6f));
        const float ceilDb = -6.0f; // un golpe a -6 dBFS ya es velocity máxima
        float v = (peakDb - thrDb) / std::max (1.0f, ceilDb - thrDb);
        v = std::clamp (v, 0.0f, 1.0f);
        v = std::pow (v, curveExp); // Curve > 0: hay que golpear más fuerte para llegar a velocity alta
        v = 0.05f + 0.95f * v;
        v += (0.75f - v) * levelAmt; // Leveling: acerca todo a una velocity constante
        return v;
    }

    double sampleRate = 44100.0;
    float hpCoef = 0.99f, releaseCoef = 0.99f;
    float threshold = 0.03f, thrDb = -30.0f, levelAmt = 0.0f, curveExp = 1.0f;
    int holdSamples = 2646, peakWindow = 132, counter = 0;
    float hpX = 0, hpY = 0, env = 0, peak = 0;
    State state = State::Armed;
};
} // namespace irk
