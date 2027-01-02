#pragma once
// The three sounds, each with two voices of its own: foundation and accent. Written by tools/patches.py, change the table there.
// A sound knows nothing about notes, a groove knows nothing about sounds.
#include <array>
#include "Synth.h"

namespace nb2
{
struct Patch { const char* name; Params foundation, accent; };
inline const std::array<Patch, 3>& patches()
{
    static const std::array<Patch, 3> list { {
        { "Tight Punch",
            [] { Params p; p.drift = 0.04f; p.velFilter = 0.5f; p.chorus = 0.0f; p.detune = 0.0f; p.subWarm = 0.3f; p.glide = 0.05f; p.pump = 0.55f; p.pumpBite = 0.35f; p.pumpLen = 0.42f; p.model = 4; p.filterType = 0; p.farbe = 0.62f; p.sub = 0.8f; p.biss = 0.42f; p.drive = 0.25f; p.reso = 0.1f; p.fBase = 750.0f; p.fEnv = 0.35f; p.fDecay = 0.07f; p.aDecay = 0.2f; p.aSustain = 0.42f; p.aRelease = 0.022f; p.pitchEnv = 5.0f; p.pitchDecay = 0.013f; p.punch = 0.5f; p.bissHp = 70.0f; p.trimDb = -2.19f; return p; }(),
            [] { Params p; p.drift = 0.04f; p.velFilter = 0.5f; p.chorus = 0.0f; p.detune = 0.0f; p.subWarm = 0.3f; p.glide = 0.05f; p.pump = 0.35f; p.pumpBite = 0.25f; p.pumpLen = 0.35f; p.model = 4; p.filterType = 0; p.farbe = 0.85f; p.sub = 0.25f; p.biss = 0.55f; p.drive = 0.2f; p.reso = 0.15f; p.fBase = 900.0f; p.fEnv = 0.4f; p.fDecay = 0.05f; p.aDecay = 0.09f; p.aSustain = 0.06f; p.aRelease = 0.03f; p.pitchEnv = 3.0f; p.pitchDecay = 0.01f; p.punch = 0.5f; p.bissHp = 90.0f; p.trimDb = -2.16f; return p; }() },
        { "Dirty Groove",
            [] { Params p; p.drift = 0.04f; p.velFilter = 0.5f; p.chorus = 0.0f; p.detune = 0.0f; p.subWarm = 0.3f; p.glide = 0.05f; p.pump = 0.55f; p.pumpBite = 0.35f; p.pumpLen = 0.42f; p.model = 2; p.filterType = 2; p.farbe = 0.35f; p.sub = 0.85f; p.biss = 0.42f; p.drive = 0.6f; p.reso = 0.28f; p.fBase = 260.0f; p.fEnv = 0.5f; p.fDecay = 0.14f; p.aDecay = 0.55f; p.aSustain = 0.62f; p.aRelease = 0.03f; p.pitchEnv = 2.0f; p.pitchDecay = 0.012f; p.punch = 0.35f; p.bissHp = 120.0f; p.dreck = 0.18f; p.trimDb = -4.76f; return p; }(),
            [] { Params p; p.drift = 0.04f; p.velFilter = 0.5f; p.chorus = 0.0f; p.detune = 0.0f; p.subWarm = 0.3f; p.glide = 0.05f; p.pump = 0.35f; p.pumpBite = 0.25f; p.pumpLen = 0.35f; p.model = 3; p.filterType = 2; p.farbe = 0.32f; p.sub = 0.25f; p.biss = 0.5f; p.drive = 0.5f; p.reso = 0.25f; p.fBase = 500.0f; p.fEnv = 0.45f; p.fDecay = 0.09f; p.aDecay = 0.14f; p.aSustain = 0.12f; p.aRelease = 0.03f; p.pitchEnv = 2.0f; p.pitchDecay = 0.012f; p.punch = 0.3f; p.bissHp = 100.0f; p.dreck = 0.12f; p.trimDb = -8.24f; return p; }() },
        { "Organ / Pluck",
            [] { Params p; p.drift = 0.04f; p.velFilter = 0.5f; p.chorus = 0.0f; p.detune = 0.0f; p.subWarm = 0.5f; p.glide = 0.05f; p.pump = 0.55f; p.pumpBite = 0.35f; p.pumpLen = 0.42f; p.model = 6; p.filterType = 0; p.farbe = 0.35f; p.sub = 0.7f; p.biss = 0.55f; p.drive = 0.15f; p.reso = 0.05f; p.fBase = 700.0f; p.fEnv = 0.35f; p.fDecay = 0.09f; p.aDecay = 0.45f; p.aSustain = 0.5f; p.aRelease = 0.045f; p.pitchEnv = 0.0f; p.pitchDecay = 0.01f; p.punch = 0.6f; p.bissHp = 60.0f; p.trimDb = -3.77f; return p; }(),
            [] { Params p; p.drift = 0.04f; p.velFilter = 0.5f; p.chorus = 0.0f; p.detune = 0.0f; p.subWarm = 0.3f; p.glide = 0.05f; p.pump = 0.35f; p.pumpBite = 0.25f; p.pumpLen = 0.35f; p.model = 6; p.filterType = 0; p.farbe = 1.0f; p.sub = 0.2f; p.biss = 0.6f; p.drive = 0.2f; p.reso = 0.05f; p.fBase = 1500.0f; p.fEnv = 0.4f; p.fDecay = 0.08f; p.aDecay = 0.16f; p.aSustain = 0.1f; p.aRelease = 0.05f; p.pitchEnv = 1.0f; p.pitchDecay = 0.008f; p.punch = 0.6f; p.bissHp = 90.0f; p.trimDb = -3.57f; return p; }() },
    } };
    return list;
}
} // namespace nb2
