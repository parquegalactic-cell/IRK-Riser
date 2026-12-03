#pragma once
#include <utility>
#include <vector>

struct IrkPreset
{
    const char* name;
    std::vector<std::pair<const char*, float>> values;   // parameter id -> value (choice = index)
};

// Anything not listed here goes back to its default (BPM / monitor / loop are never touched).
inline const std::vector<IrkPreset>& irkPresets()
{
    static const std::vector<IrkPreset> p = {
        { "Clean Reverse",        { { "type", 0 }, { "length", 5 }, { "size", 0.70f }, { "tone", 0.60f }, { "build", 0.50f }, { "sweep", 0.15f } } },
        { "Long Wash 4 Bars",     { { "type", 0 }, { "length", 7 }, { "size", 0.95f }, { "tone", 0.45f }, { "width", 1.6f }, { "build", 0.70f }, { "sweep", 0.35f } } },
        { "Short Lift 1 Bar",     { { "type", 0 }, { "length", 3 }, { "size", 0.40f }, { "tone", 0.75f }, { "build", 0.30f } } },
        { "Dry Word Drop",        { { "type", 0 }, { "length", 3 }, { "size", 0.60f }, { "dryEnd", 1 }, { "build", 0.40f } } },
        { "Shimmer Heaven",       { { "type", 1 }, { "length", 5 }, { "size", 0.85f }, { "tone", 0.85f }, { "width", 1.7f }, { "chorusOn", 1 }, { "chorusMix", 0.4f } } },
        { "Stutter Build",        { { "type", 2 }, { "length", 5 }, { "size", 0.50f }, { "build", 0.60f }, { "sweep", 0.25f } } },
        { "Granular Storm",       { { "type", 3 }, { "length", 5 }, { "size", 0.65f }, { "noise", 0.15f }, { "chorusOn", 1 }, { "chorusMix", 0.35f } } },
        { "Gated Pulse 1/16",     { { "type", 4 }, { "length", 5 }, { "size", 0.60f }, { "tremRate", 3 }, { "tremDepth", 0.9f }, { "tremAccel", 0.5f } } },
        { "Tape Rise +12",        { { "type", 5 }, { "length", 5 }, { "pitch", 12 }, { "sweep", 0.30f }, { "size", 0.50f } } },
        { "Pitch Dive Reverse",   { { "type", 0 }, { "length", 5 }, { "pitch", 19 }, { "build", 0.80f }, { "size", 0.75f }, { "sweep", 0.20f } } },
        { "Noise Sweep Rise",     { { "type", 0 }, { "length", 7 }, { "noise", 0.60f }, { "sweep", 0.80f }, { "size", 0.80f }, { "build", 0.70f } } },
        { "Phaser Tension",       { { "type", 1 }, { "length", 7 }, { "phaserOn", 1 }, { "phaserMix", 0.6f }, { "sweep", 0.50f }, { "size", 0.90f } } },
        { "Vocal Stutter 1/16",   { { "mode", 1 }, { "repeats", 8 }, { "rate", 3 }, { "fadeIn", 0.4f }, { "pan", 0.5f }, { "revLevel", 0.25f } } },
        { "Accel Reverse Stutter",{ { "mode", 1 }, { "repeats", 12 }, { "rate", 1 }, { "accel", 1 }, { "reverse", 1 }, { "fadeIn", 0.6f }, { "revLevel", 0.3f } } },
        { "Trap 1/32 Wash",       { { "mode", 1 }, { "repeats", 16 }, { "rate", 5 }, { "pan", 0.8f }, { "revLevel", 0.55f }, { "size", 0.85f }, { "chorusOn", 1 } } },
        { "Stutter Phaser 1/8T",  { { "mode", 1 }, { "repeats", 6 }, { "rate", 2 }, { "phaserOn", 1 }, { "fadeIn", 0.2f }, { "revLevel", 0.35f } } },
    };
    return p;
}
