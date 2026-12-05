#pragma once
#include <utility>
#include <vector>

struct IrkPreset
{
    const char* category;
    const char* name;
    std::vector<std::pair<const char*, float>> values;   // parameter id -> value (choice = index)
};

// Anything not listed here goes back to its default (BPM / monitor / loop are never touched).
// length: 0=1 beat 1=2 beats 2=3 beats 3=1 bar 4=1.5 bars 5=2 bars 6=3 bars 7=4 bars 8=6 bars 9=8 bars
// types:  0=Clean Reverse 1=Shimmer 2=Stutter Build 3=Granular 4=Gated 5=Tape Rise
// rates:  0=1/4 1=1/8 2=1/8T 3=1/16 4=1/16T 5=1/32 6=1/64
inline const std::vector<IrkPreset>& irkPresets()
{
    static const std::vector<IrkPreset> p = {
        // ------------------------------------------------------------------ SUAVES (pleasant, short, easy to place)
        { "SUAVES", "Soft Reverse Lift",   { { "type", 0 }, { "length", 1 }, { "size", 0.45f }, { "tone", 0.60f }, { "build", 0.45f }, { "sweep", 0.10f }, { "endFade", 0.15f } } },
        { "SUAVES", "Dreamy Rise",         { { "type", 1 }, { "length", 3 }, { "size", 0.65f }, { "tone", 0.70f }, { "build", 0.50f }, { "width", 1.4f }, { "sweep", 0.15f } } },
        { "SUAVES", "Warm Swell",          { { "type", 0 }, { "length", 3 }, { "size", 0.60f }, { "tone", 0.30f }, { "build", 0.40f }, { "width", 1.2f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.35f }, { "tremWave", 0 }, { "tremShape", 0.1f } } },
        { "SUAVES", "Airy Shimmer Lift",   { { "type", 1 }, { "length", 1 }, { "size", 0.55f }, { "tone", 0.85f }, { "build", 0.55f }, { "width", 1.5f } } },
        { "SUAVES", "Subtle Build 2 Beats",{ { "type", 0 }, { "length", 1 }, { "size", 0.30f }, { "tone", 0.65f }, { "build", 0.65f }, { "hpRise", 0.25f }, { "noise", 0.10f } } },
        { "SUAVES", "Vocal Halo",          { { "type", 1 }, { "length", 3 }, { "size", 0.75f }, { "tone", 0.75f }, { "build", 0.35f }, { "width", 1.7f }, { "chorusOn", 1 }, { "chorusMix", 0.35f } } },
        { "SUAVES", "Clean Sweep",         { { "type", 0 }, { "length", 2 }, { "size", 0.40f }, { "tone", 0.70f }, { "build", 0.50f }, { "sweep", 0.45f }, { "hpRise", 0.20f } } },
        { "SUAVES", "Slow Breath",         { { "type", 0 }, { "length", 3 }, { "size", 0.70f }, { "tone", 0.50f }, { "build", 0.45f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.45f }, { "tremWave", 1 }, { "tremShape", 0.2f }, { "tremAccel", 0.1f } } },
        // ------------------------------------------------------------------ PUMP ACEL (slow -> fast, or fast -> slow)
        { "PUMP ACEL", "Pump Lento a Rapido",  { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.80f }, { "tremWave", 0 }, { "tremShape", 0.30f }, { "tremAccel", 0.60f }, { "tremWhen", 0.5f } } },
        { "PUMP ACEL", "Acelera Suave",         { { "type", 1 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.60f }, { "tremWave", 1 }, { "tremAccel", 0.40f }, { "tremWhen", 0.6f } } },
        { "PUMP ACEL", "Acelera al Final",      { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.85f }, { "tremWave", 4 }, { "tremAccel", 0.85f }, { "tremWhen", 0.9f } } },
        { "PUMP ACEL", "Acelera al Inicio",     { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.80f }, { "tremAccel", 0.70f }, { "tremWhen", 0.15f } } },
        { "PUMP ACEL", "Rapido a Lento (frena)",{ { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremDepth", 0.80f }, { "tremWave", 0 }, { "tremAccel", -0.60f }, { "tremWhen", 0.5f } } },
        { "PUMP ACEL", "Frenada Larga",         { { "type", 1 }, { "length", 5 }, { "tremOn", 1 }, { "tremRate", 2 }, { "tremDepth", 0.70f }, { "tremWave", 1 }, { "tremAccel", -0.80f }, { "tremWhen", 0.3f } } },
        { "PUMP ACEL", "Pulso Acelerado",       { { "type", 4 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.90f }, { "tremWave", 3 }, { "tremShape", 0.6f }, { "tremAccel", 0.80f }, { "tremWhen", 0.6f } } },
        { "PUMP ACEL", "Cuadrada x16",          { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 1.00f }, { "tremWave", 2 }, { "tremShape", 0.5f }, { "tremAccel", 1.00f }, { "tremWhen", 0.7f } } },
        { "PUMP ACEL", "Pump Viaja",            { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.75f }, { "tremAccel", 0.50f }, { "panPat", 1 }, { "panWidth", 0.7f }, { "lvFadeOut", 0.15f } } },
        { "PUMP ACEL", "Pump Vaiven Acelerado", { { "type", 1 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.70f }, { "tremAccel", 0.50f }, { "panPat", 4 }, { "panSpeed", 2.0f }, { "panWidth", 0.6f } } },
        { "PUMP ACEL", "Entra Izq, Sale Der",   { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.60f }, { "tremAccel", 0.60f }, { "panPat", 1 }, { "lvFadeIn", 0.20f } } },
        { "PUMP ACEL", "Pump Zigzag",           { { "type", 0 }, { "length", 3 }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremDepth", 0.70f }, { "tremAccel", 0.40f }, { "panPat", 6 }, { "panSpeed", 4.0f }, { "panWidth", 0.6f } } },
        // ------------------------------------------------------------------ REVERSE
        { "REVERSE", "Wave Rise 1 Bar",     { { "type", 0 }, { "length", 3 }, { "size", 0.60f }, { "tone", 0.65f }, { "build", 0.60f }, { "sweep", 0.15f }, { "hpRise", 0.15f } } },
        { "REVERSE", "Wave Rise 2 Bars",    { { "type", 0 }, { "length", 5 }, { "size", 0.75f }, { "tone", 0.60f }, { "build", 0.65f }, { "sweep", 0.20f }, { "width", 1.4f } } },
        { "REVERSE", "Wave Quick 2 Beats",  { { "type", 0 }, { "length", 1 }, { "size", 0.35f }, { "tone", 0.70f }, { "build", 0.60f } } },
        { "REVERSE", "Wave Wide 2 Bars",    { { "type", 0 }, { "length", 5 }, { "size", 0.90f }, { "tone", 0.55f }, { "build", 0.75f }, { "width", 1.7f }, { "sweep", 0.30f } } },
        { "REVERSE", "Wave Shimmer",        { { "type", 1 }, { "length", 5 }, { "size", 0.70f }, { "tone", 0.80f }, { "build", 0.60f }, { "width", 1.5f } } },
        { "PUMP", "Slow Pump", { { "type", 0 }, { "length", 3 }, { "size", 0.8f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.8f }, { "tremWave", 0 }, { "tremShape", 0.3f }, { "tremAccel", 0.15f } } },
        { "PUMP", "Slow Pump Wide", { { "type", 1 }, { "length", 5 }, { "size", 0.8f }, { "tone", 0.8f }, { "width", 1.6f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.7f }, { "tremWave", 0 }, { "tremShape", 0.2f } } },
        { "PUMP", "Square Pump 1/8", { { "type", 0 }, { "length", 3 }, { "size", 0.7f }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.9f }, { "tremWave", 2 }, { "tremShape", 0.8f }, { "tremAccel", 0.3f } } },
        { "PUMP", "Sidechain Swell", { { "type", 0 }, { "length", 3 }, { "size", 0.75f }, { "build", 0.6f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.85f }, { "tremWave", 4 }, { "tremShape", 0.5f } } },
        { "PUMP", "Hard Sidechain 1/8", { { "type", 0 }, { "length", 3 }, { "size", 0.6f }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 1.0f }, { "tremWave", 4 }, { "tremShape", 0.9f }, { "tremAccel", 0.4f } } },
        { "PUMP", "Pulse Gate 1/16", { { "type", 0 }, { "length", 3 }, { "size", 0.6f }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremDepth", 1.0f }, { "tremWave", 3 }, { "tremShape", 0.7f }, { "tremAccel", 0.5f } } },
        { "PUMP", "Triangle Wobble", { { "type", 0 }, { "length", 3 }, { "size", 0.7f }, { "tremOn", 1 }, { "tremRate", 2 }, { "tremDepth", 0.7f }, { "tremWave", 1 }, { "tremShape", 0.3f } } },
        { "PUMP", "Soft Heartbeat", { { "type", 0 }, { "length", 5 }, { "size", 0.9f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.6f }, { "tremWave", 0 }, { "tremShape", 0.1f } } },
        { "PUMP", "Fast Square Rise", { { "type", 0 }, { "length", 3 }, { "size", 0.6f }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremDepth", 1.0f }, { "tremWave", 2 }, { "tremShape", 1.0f }, { "tremAccel", 0.8f } } },
        { "PUMP", "Pump Drive", { { "type", 0 }, { "length", 3 }, { "size", 0.7f }, { "drive", 0.4f }, { "sweep", 0.3f }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.8f }, { "tremWave", 0 }, { "tremShape", 0.5f } } },
        { "PUMP", "Shimmer Pump", { { "type", 1 }, { "length", 5 }, { "size", 0.85f }, { "tone", 0.85f }, { "width", 1.7f }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 0.6f }, { "tremWave", 0 }, { "tremShape", 0.4f } } },
        { "PUMP", "Tape Pump", { { "type", 5 }, { "length", 3 }, { "pitch", 7 }, { "tremOn", 1 }, { "tremRate", 2 }, { "tremDepth", 0.7f }, { "tremWave", 1 }, { "tremShape", 0.5f }, { "tremAccel", 0.4f } } },
        { "SECUENCIA", "Hype de Rap (repeticiones)", { { "type", 6 }, { "length", 5 }, { "pitch", 12 }, { "curve", 0.5f }, { "seqAccel", 0.6f }, { "revLevel", 0.15f }, { "noise", 0.2f }, { "drive", 0.25f }, { "hpRise", 0.2f } } },
        { "SECUENCIA", "Sirena de Voz", { { "type", 7 }, { "length", 5 }, { "pitch", 24 }, { "curve", 0.7f }, { "sweep", 0.55f }, { "noise", 0.15f }, { "revLevel", 0.2f } } },
        { "SECUENCIA", "Trocitos al Azar (hype)", { { "type", 8 }, { "length", 7 }, { "seqSlices", 8 }, { "seqGate", 0.8f }, { "pitch", 19 }, { "curve", 0.75f }, { "noise", 0.4f }, { "sweep", 0.8f }, { "seqAccel", 0.6f }, { "drive", 0.3f }, { "seqSeed", 11 }, { "revLevel", 0.2f } } },
        { "SECUENCIA", "Pedacitos de tu Voz", { { "type", 8 }, { "length", 5 }, { "seqSlices", 6 }, { "seqGate", 0.7f }, { "pitch", 14 }, { "seqAccel", 0.3f }, { "sweep", 0.7f }, { "noise", 0.25f }, { "revLevel", 0.2f } } },
        { "SECUENCIA", "Build-up EDM", { { "type", 9 }, { "length", 7 }, { "pitch", 19 }, { "curve", 0.75f }, { "noise", 0.55f }, { "hpRise", 0.5f }, { "sweep", 0.8f }, { "drive", 0.4f }, { "seqAccel", 0.6f }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremDepth", 0.5f }, { "tremWave", 2 }, { "tremShape", 0.7f }, { "tremAccel", 0.6f }, { "revLevel", 0.25f } } },
        { "SECUENCIA", "Roll Acelerado", { { "type", 9 }, { "length", 3 }, { "pitch", 12 }, { "seqAccel", 0.7f }, { "hpRise", 0.3f }, { "revLevel", 0.15f } } },
        { "SECUENCIA", "Chops Trap", { { "type", 11 }, { "length", 5 }, { "seqSlices", 8 }, { "seqGate", 0.7f }, { "seqDens", 0.55f }, { "seqSeed", 5 }, { "echoOn", 1 }, { "echoMix", 0.2f }, { "revLevel", 0.2f } } },
        { "SECUENCIA", "Chops Cuatro por Cuatro", { { "type", 12 }, { "length", 5 }, { "seqSlices", 6 }, { "seqGate", 0.9f }, { "seqDens", 0.7f }, { "seqSeed", 9 }, { "revLevel", 0.15f } } },
        { "SECUENCIA", "Chops Sincopados", { { "type", 13 }, { "length", 5 }, { "seqSlices", 8 }, { "seqSwing", 0.25f }, { "seqGate", 0.75f }, { "seqDens", 0.6f }, { "seqSeed", 14 }, { "echoOn", 1 }, { "echoMix", 0.25f }, { "revLevel", 0.2f } } },
        { "SECUENCIA", "Voz en Rolls", { { "type", 14 }, { "length", 5 }, { "seqSlices", 8 }, { "seqGate", 0.8f }, { "seqDens", 0.75f }, { "seqSeed", 3 }, { "revLevel", 0.15f } } },
        { "SECUENCIA", "Melodia de Voz", { { "type", 15 }, { "length", 5 }, { "seqSlices", 6 }, { "seqGate", 0.95f }, { "seqDens", 0.8f }, { "seqSeed", 21 }, { "echoOn", 1 }, { "echoMix", 0.3f }, { "revLevel", 0.25f } } },
        { "SECUENCIA", "Chops Caoticos", { { "type", 16 }, { "length", 5 }, { "seqSlices", 12 }, { "seqGate", 0.6f }, { "seqDens", 0.9f }, { "seqSeed", 63 }, { "revLevel", 0.2f } } },
        { "BEAT", "Beat: Cortes cada 2 Compases", { { "type", 17 }, { "length", 7 }, { "seqDens", 0.5f }, { "seqSeed", 5 }, { "revLevel", 0.15f } } },
        { "BEAT", "Beat: Stutter de Rap", { { "type", 18 }, { "length", 5 }, { "seqDens", 0.4f }, { "revLevel", 0.1f } } },
        { "BEAT", "Beat: Roll de Caja Trap", { { "type", 19 }, { "length", 5 }, { "seqDens", 0.5f }, { "seqAccel", 0.6f }, { "revLevel", 0.1f } } },
        { "BEAT", "Beat: Reverso + Drop", { { "type", 20 }, { "length", 5 }, { "seqDens", 0.5f }, { "sweep", 0.5f }, { "revLevel", 0.25f } } },
        { "BEAT", "Beat: Freno de Cinta", { { "type", 10 }, { "length", 3 }, { "seqAccel", 0.5f }, { "revLevel", 0.15f } } },
        { "BEAT", "Beat: Build-up Final", { { "type", 19 }, { "length", 5 }, { "seqDens", 1.0f }, { "seqAccel", 0.8f }, { "hpRise", 0.85f }, { "sweep", 0.85f }, { "noise", 0.3f }, { "revLevel", 0.2f } } },
        { "COMPLEJOS", "Reverso Dramatico", { { "type", 0 }, { "length", 5 }, { "size", 0.95f }, { "tone", 0.45f }, { "build", 0.65f }, { "sweep", 0.3f }, { "width", 1.4f } } },
        { "COMPLEJOS", "Cinematic Tension", { { "type", 1 }, { "length", 7 }, { "size", 0.95f }, { "tone", 0.55f }, { "build", 0.8f }, { "pitch", 12 }, { "curve", 0.8f }, { "sweep", 0.6f }, { "hpRise", 0.4f }, { "noise", 0.25f }, { "phaserOn", 1 }, { "phaserMix", 0.5f }, { "echoOn", 1 }, { "echoMix", 0.3f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.4f }, { "tremWave", 0 }, { "tremAccel", 0.5f } } },
        { "COMPLEJOS", "EDM Vocal Lift", { { "type", 2 }, { "length", 7 }, { "pitch", 19 }, { "curve", 0.7f }, { "sweep", 0.8f }, { "hpRise", 0.6f }, { "noise", 0.45f }, { "drive", 0.25f }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremDepth", 0.6f }, { "tremWave", 2 }, { "tremShape", 0.6f }, { "tremAccel", 0.8f }, { "chorusOn", 1 }, { "chorusMix", 0.4f } } },
        { "COMPLEJOS", "Hyper Pop Rise", { { "type", 5 }, { "length", 5 }, { "pitch", 24 }, { "curve", 0.6f }, { "chorusOn", 1 }, { "chorusMix", 0.6f }, { "echoOn", 1 }, { "echoMix", 0.35f }, { "drive", 0.3f }, { "sweep", 0.5f }, { "tremOn", 1 }, { "tremRate", 2 }, { "tremWave", 1 }, { "tremDepth", 0.5f }, { "tremAccel", 0.7f } } },
        { "COMPLEJOS", "Dark Pulse Build", { { "type", 4 }, { "length", 7 }, { "size", 0.8f }, { "tone", 0.3f }, { "drive", 0.4f }, { "sweep", 0.7f }, { "noise", 0.3f }, { "tremOn", 1 }, { "tremRate", 1 }, { "tremDepth", 1.0f }, { "tremWave", 4 }, { "tremShape", 0.8f }, { "tremAccel", 0.9f } } },
        { "COMPLEJOS", "Granular Storm", { { "type", 3 }, { "length", 7 }, { "size", 0.9f }, { "build", 0.7f }, { "pitch", 12 }, { "sweep", 0.5f }, { "noise", 0.35f }, { "phaserOn", 1 }, { "phaserMix", 0.6f }, { "echoOn", 1 }, { "echoMix", 0.4f }, { "width", 1.8f } } },
        { "COMPLEJOS", "Infinite Shepard", { { "type", 1 }, { "length", 9 }, { "pitch", 24 }, { "curve", 0.5f }, { "size", 1.0f }, { "hpRise", 0.5f }, { "sweep", 0.7f }, { "noise", 0.2f }, { "chorusOn", 1 }, { "chorusMix", 0.5f }, { "tremOn", 1 }, { "tremRate", 0 }, { "tremDepth", 0.3f }, { "tremWave", 0 } } },
        { "COMPLEJOS", "Rap Hype Layers", { { "type", 6 }, { "length", 5 }, { "pitch", 12 }, { "seqAccel", 0.7f }, { "noise", 0.25f }, { "drive", 0.3f }, { "hpRise", 0.3f }, { "echoOn", 1 }, { "echoMix", 0.25f }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremWave", 3 }, { "tremDepth", 0.7f }, { "tremAccel", 0.6f } } },
        { "COMPLEJOS", "Siren Wash", { { "type", 7 }, { "length", 5 }, { "pitch", 24 }, { "curve", 0.7f }, { "sweep", 0.6f }, { "echoOn", 1 }, { "echoMix", 0.4f }, { "phaserOn", 1 }, { "phaserMix", 0.5f }, { "chorusOn", 1 }, { "chorusMix", 0.4f }, { "revLevel", 0.5f }, { "size", 0.9f } } },
        { "COMPLEJOS", "Chop Build 4 Bars", { { "type", 11 }, { "length", 7 }, { "seqSlices", 8 }, { "seqDens", 0.8f }, { "seqGate", 0.6f }, { "pitch", 12 }, { "curve", 0.8f }, { "noise", 0.3f }, { "hpRise", 0.5f }, { "sweep", 0.7f }, { "tremOn", 1 }, { "tremRate", 3 }, { "tremWave", 2 }, { "tremAccel", 0.8f }, { "revLevel", 0.3f } } },
        { "COMPLEJOS", "Glitch Drop Lift", { { "type", 16 }, { "length", 5 }, { "seqDens", 0.9f }, { "seqSlices", 12 }, { "pitch", 7 }, { "echoOn", 1 }, { "echoMix", 0.4f }, { "drive", 0.3f }, { "hpRise", 0.4f } } },
        { "COMPLEJOS", "Reverse Choir", { { "type", 1 }, { "length", 5 }, { "tone", 0.9f }, { "width", 1.9f }, { "size", 0.9f }, { "build", 0.7f }, { "chorusOn", 1 }, { "chorusMix", 0.7f }, { "echoOn", 1 }, { "echoMix", 0.3f }, { "phaserOn", 1 }, { "phaserMix", 0.3f }, { "pitch", 12 }, { "curve", 0.3f } } },
        { "REVERSE 2", "Clean Reverse",       { { "type", 0 }, { "length", 5 }, { "size", 0.70f }, { "tone", 0.60f }, { "build", 0.50f }, { "sweep", 0.15f } } },
        { "REVERSE 2", "Short Lift 1 Bar",    { { "type", 0 }, { "length", 3 }, { "size", 0.40f }, { "tone", 0.75f }, { "build", 0.30f } } },
        { "REVERSE 2", "Tight 1 Beat Suck",   { { "type", 0 }, { "length", 0 }, { "size", 0.25f }, { "tone", 0.70f }, { "build", 0.60f }, { "endFade", 0.0f } } },
        { "REVERSE 2", "Long Wash 4 Bars",    { { "type", 0 }, { "length", 7 }, { "size", 0.95f }, { "tone", 0.45f }, { "width", 1.6f }, { "build", 0.70f }, { "sweep", 0.35f } } },
        { "REVERSE 2", "Huge 8 Bars",         { { "type", 0 }, { "length", 9 }, { "size", 1.00f }, { "tone", 0.50f }, { "width", 1.8f }, { "build", 0.85f }, { "sweep", 0.40f }, { "hpRise", 0.30f } } },
        { "REVERSE 2", "Dry Word Drop",       { { "type", 0 }, { "length", 3 }, { "size", 0.60f }, { "dryEnd", 1 }, { "build", 0.40f } } },
        { "REVERSE 2", "Dark Reverse",        { { "type", 0 }, { "length", 6 }, { "size", 0.90f }, { "tone", 0.15f }, { "build", 0.60f }, { "sweep", 0.55f } } },
        { "REVERSE 2", "Bright Air",          { { "type", 0 }, { "length", 5 }, { "size", 0.60f }, { "tone", 1.00f }, { "hpRise", 0.50f }, { "width", 1.4f } } },
        { "REVERSE 2", "Wide Cinema",         { { "type", 0 }, { "length", 8 }, { "size", 1.00f }, { "tone", 0.55f }, { "width", 2.0f }, { "build", 0.80f }, { "chorusOn", 1 }, { "chorusMix", 0.3f } } },
        { "REVERSE 2", "Pre-Drop Suction",    { { "type", 0 }, { "length", 6 }, { "size", 0.70f }, { "pitch", 5 }, { "hpRise", 0.80f }, { "build", 0.70f }, { "endFade", 0.0f } } },
        // ------------------------------------------------------------------ SHIMMER
        { "SHIMMER", "Shimmer Heaven",      { { "type", 1 }, { "length", 5 }, { "size", 0.85f }, { "tone", 0.85f }, { "width", 1.7f }, { "chorusOn", 1 }, { "chorusMix", 0.4f } } },
        { "SHIMMER", "Angel Choir",         { { "type", 1 }, { "length", 7 }, { "size", 1.00f }, { "tone", 0.90f }, { "width", 2.0f }, { "chorusOn", 1 }, { "chorusMix", 0.6f }, { "build", 0.7f } } },
        { "SHIMMER", "Shimmer Phaser",      { { "type", 1 }, { "length", 7 }, { "phaserOn", 1 }, { "phaserMix", 0.6f }, { "sweep", 0.50f }, { "size", 0.90f } } },
        { "SHIMMER", "Glass Rise +12",      { { "type", 1 }, { "length", 5 }, { "pitch", 12 }, { "curve", 0.7f }, { "tone", 1.0f }, { "echoOn", 1 }, { "echoMix", 0.35f } } },
        { "SHIMMER", "Dreamy Echo",         { { "type", 1 }, { "length", 6 }, { "size", 0.80f }, { "echoOn", 1 }, { "echoMix", 0.55f }, { "tone", 0.7f }, { "width", 1.6f } } },
        // ------------------------------------------------------------------ STUTTER BUILD
        { "STUTTER BUILD", "Stutter Build",       { { "type", 2 }, { "length", 5 }, { "size", 0.50f }, { "build", 0.60f }, { "sweep", 0.25f } } },
        { "STUTTER BUILD", "Fast Chops",          { { "type", 2 }, { "length", 3 }, { "size", 0.35f }, { "build", 0.90f }, { "hpRise", 0.3f } } },
        { "STUTTER BUILD", "Stutter Echo",        { { "type", 2 }, { "length", 6 }, { "size", 0.60f }, { "echoOn", 1 }, { "echoMix", 0.5f }, { "sweep", 0.3f } } },
        { "STUTTER BUILD", "Rising Stutter +7",   { { "type", 2 }, { "length", 5 }, { "pitch", 7 }, { "curve", 0.6f }, { "sweep", 0.35f }, { "build", 0.7f } } },
        // ------------------------------------------------------------------ GRANULAR
        { "GRANULAR", "Granular Storm",     { { "type", 3 }, { "length", 5 }, { "size", 0.65f }, { "noise", 0.15f }, { "chorusOn", 1 }, { "chorusMix", 0.35f } } },
        { "GRANULAR", "Swarm",              { { "type", 3 }, { "length", 6 }, { "size", 0.55f }, { "noise", 0.30f }, { "drive", 0.30f }, { "hpRise", 0.4f } } },
        { "GRANULAR", "Glitch Cloud",       { { "type", 3 }, { "length", 3 }, { "size", 0.30f }, { "pitch", 5 }, { "drive", 0.2f }, { "width", 1.8f } } },
        { "GRANULAR", "Granular Wash",      { { "type", 3 }, { "length", 8 }, { "size", 1.00f }, { "tone", 0.5f }, { "width", 2.0f }, { "sweep", 0.4f } } },
        // ------------------------------------------------------------------ GATED
        { "GATED", "Gated Pulse 1/16",      { { "type", 4 }, { "length", 5 }, { "size", 0.60f }, { "tremRate", 3 }, { "tremDepth", 0.9f }, { "tremAccel", 0.5f } } },
        { "GATED", "Trance Gate 1/8",       { { "type", 4 }, { "length", 6 }, { "size", 0.70f }, { "tremRate", 1 }, { "tremDepth", 1.0f }, { "tremAccel", 0.8f }, { "hpRise", 0.3f } } },
        { "GATED", "Machine Gun 1/32",      { { "type", 4 }, { "length", 5 }, { "size", 0.45f }, { "tremRate", 5 }, { "tremDepth", 1.0f }, { "tremAccel", 0.4f }, { "drive", 0.25f } } },
        { "GATED", "Slow Pump 1/4",         { { "type", 4 }, { "length", 7 }, { "size", 0.80f }, { "tremRate", 0 }, { "tremDepth", 0.8f }, { "tremAccel", 0.2f }, { "sweep", 0.3f } } },
        { "GATED", "Stutter Gate Drive",    { { "type", 4 }, { "length", 5 }, { "tremRate", 4 }, { "tremDepth", 0.95f }, { "tremAccel", 0.7f }, { "drive", 0.6f }, { "noise", 0.2f } } },
        // ------------------------------------------------------------------ TAPE STOP
        { "TAPE STOP", "Tape Stop Clasico",     { { "type", 10 }, { "length", 1 }, { "seqAccel", 0.50f }, { "seqDens", 0.0f }, { "revLevel", 0.05f } } },
        { "TAPE STOP", "Tape Stop DJ",          { { "type", 10 }, { "length", 1 }, { "seqAccel", 0.50f }, { "seqDens", 0.0f }, { "revLevel", 0.05f } } },
        { "TAPE STOP", "Freno Brusco",          { { "type", 10 }, { "length", 0 }, { "seqAccel", 1.00f }, { "seqDens", 0.3f }, { "revLevel", 0.0f } } },
        { "TAPE STOP", "Freno Tardio",          { { "type", 10 }, { "length", 3 }, { "seqAccel", 0.60f }, { "seqDens", 0.8f }, { "revLevel", 0.1f } } },
        { "TAPE STOP", "Tape Stop Lento",       { { "type", 10 }, { "length", 3 }, { "seqAccel", 0.15f }, { "seqDens", 0.0f }, { "revLevel", 0.2f } } },
        { "TAPE STOP", "Freno Largo 2 Compases",{ { "type", 10 }, { "length", 5 }, { "seqAccel", 0.25f }, { "seqDens", 0.2f }, { "revLevel", 0.3f } } },
        { "TAPE STOP", "Tape Stop Wow",         { { "type", 10 }, { "length", 3 }, { "seqAccel", 0.40f }, { "seqDens", 0.3f }, { "seqSwing", 0.8f }, { "revLevel", 0.1f } } },
        { "TAPE STOP", "Tape Stop + Eco",       { { "type", 10 }, { "length", 1 }, { "seqAccel", 0.50f }, { "seqDens", 0.1f }, { "echoOn", 1 }, { "echoMix", 0.5f }, { "revLevel", 0.1f } } },
        { "TAPE STOP", "Tape Stop Espacial",    { { "type", 10 }, { "length", 3 }, { "seqAccel", 0.30f }, { "seqDens", 0.1f }, { "revLevel", 0.6f }, { "tone", 0.4f } } },
        // ------------------------------------------------------------------ TAPE
        { "TAPE", "Gentle Tape Rise",    { { "type", 5 }, { "length", 1 }, { "pitch", 4 }, { "size", 0.35f }, { "tone", 0.55f }, { "build", 0.40f } } },
        { "TAPE", "Tape Rise +12",          { { "type", 5 }, { "length", 5 }, { "pitch", 12 }, { "sweep", 0.30f }, { "size", 0.50f } } },
        { "TAPE", "Siren +24",              { { "type", 5 }, { "length", 6 }, { "pitch", 24 }, { "curve", 0.8f }, { "size", 0.4f }, { "sweep", 0.2f } } },
        { "TAPE", "Slow Tape +7",           { { "type", 5 }, { "length", 7 }, { "pitch", 7 }, { "curve", 0.2f }, { "size", 0.6f }, { "tone", 0.4f } } },
        { "TAPE", "Tape Phaser",            { { "type", 5 }, { "length", 6 }, { "pitch", 10 }, { "phaserOn", 1 }, { "phaserMix", 0.6f }, { "sweep", 0.4f } } },
        // ------------------------------------------------------------------ FX / CREATIVE
        { "CREATIVE", "Pitch Dive Reverse", { { "type", 0 }, { "length", 5 }, { "pitch", 19 }, { "curve", 0.75f }, { "build", 0.80f }, { "size", 0.75f }, { "sweep", 0.20f } } },
        { "CREATIVE", "Noise Sweep Rise",   { { "type", 0 }, { "length", 7 }, { "noise", 0.60f }, { "sweep", 0.80f }, { "size", 0.80f }, { "build", 0.70f } } },
        { "CREATIVE", "Phaser Tension",     { { "type", 0 }, { "length", 7 }, { "phaserOn", 1 }, { "phaserMix", 0.6f }, { "sweep", 0.50f }, { "size", 0.90f }, { "hpRise", 0.3f } } },
        { "CREATIVE", "Lo-Fi Radio",        { { "type", 0 }, { "length", 5 }, { "drive", 0.70f }, { "lowCut", 300 }, { "tone", 0.30f }, { "size", 0.50f } } },
        { "CREATIVE", "Distorted Rise",     { { "type", 3 }, { "length", 5 }, { "drive", 0.90f }, { "noise", 0.30f }, { "hpRise", 0.5f }, { "size", 0.5f } } },
        { "CREATIVE", "Underwater",         { { "type", 1 }, { "length", 6 }, { "tone", 0.10f }, { "sweep", 0.90f }, { "chorusOn", 1 }, { "chorusMix", 0.5f }, { "size", 0.9f } } },
        { "CREATIVE", "Slow Burn 8 Bars",   { { "type", 0 }, { "length", 9 }, { "build", 1.0f }, { "size", 0.9f }, { "sweep", 0.6f }, { "noise", 0.2f }, { "hpRise", 0.4f }, { "pitch", 5 }, { "curve", 0.9f } } },
        // ------------------------------------------------------------------ STUTTERS
        { "STUTTERS", "Vocal Stutter 1/16",   { { "mode", 1 }, { "repeats", 8 }, { "rate", 3 }, { "fadeIn", 0.4f }, { "pan", 0.5f }, { "revLevel", 0.25f } } },
        { "STUTTERS", "Accel Reverse Stutter",{ { "mode", 1 }, { "repeats", 12 }, { "rate", 1 }, { "accel", 1 }, { "reverse", 1 }, { "fadeIn", 0.6f }, { "revLevel", 0.3f } } },
        { "STUTTERS", "Trap 1/32 Wash",       { { "mode", 1 }, { "repeats", 16 }, { "rate", 5 }, { "pan", 0.8f }, { "revLevel", 0.55f }, { "size", 0.85f }, { "chorusOn", 1 } } },
        { "STUTTERS", "Stutter Phaser 1/8T",  { { "mode", 1 }, { "repeats", 6 }, { "rate", 2 }, { "phaserOn", 1 }, { "fadeIn", 0.2f }, { "revLevel", 0.35f } } },
        { "STUTTERS", "Echo Stutter 1/8",     { { "mode", 1 }, { "repeats", 6 }, { "rate", 1 }, { "echoOn", 1 }, { "echoMix", 0.5f }, { "revLevel", 0.3f } } },
        { "STUTTERS", "Slow Stutter 1/4",     { { "mode", 1 }, { "repeats", 4 }, { "rate", 0 }, { "fadeIn", 0.3f }, { "pan", 0.3f }, { "revLevel", 0.4f }, { "size", 0.8f } } },
        { "STUTTERS", "Hyper Burst 1/64",     { { "mode", 1 }, { "repeats", 28 }, { "rate", 6 }, { "fadeIn", 0.8f }, { "pan", 0.9f }, { "revLevel", 0.2f }, { "drive", 0.3f } } },
        { "STUTTERS", "Ping-Pong Chop",       { { "mode", 1 }, { "repeats", 10 }, { "rate", 3 }, { "pan", 1.0f }, { "echoOn", 1 }, { "echoMix", 0.4f }, { "revLevel", 0.2f } } },
        { "STUTTERS", "Reverse Swell Stutter",{ { "mode", 1 }, { "repeats", 14 }, { "rate", 3 }, { "reverse", 1 }, { "accel", 1 }, { "fadeIn", 1.0f }, { "revLevel", 0.5f }, { "size", 0.9f } } },
        { "STUTTERS", "Dirty Stutter",        { { "mode", 1 }, { "repeats", 12 }, { "rate", 4 }, { "drive", 0.7f }, { "lowCut", 200 }, { "revLevel", 0.15f } } },
    };
    return p;
}
