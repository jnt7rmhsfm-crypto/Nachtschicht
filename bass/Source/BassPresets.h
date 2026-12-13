#pragma once
// Curated dark tech house basses (references: TOBEHONEST "Help", Franky Rizardo "Faith" / "Marido Dansa").
// A preset never touches Cutoff: that knob belongs to your automation. It sets the filter's
// base instead, so Cutoff at 50 % sounds right for every preset.

#include <vector>
#include "BassCore.h"
#include "BassTrims.h"

namespace nb
{
struct Preset
{
    const char* name;
    int line;          // default bass line (index into bassLines())
    Params p;
};

inline Params make (float sub, float biss, float drive, float pump, float reso, float fBase, float fEnv, float fDecay,
                    float aDecay, float aSustain, float aRelease, float glide, float wave, float detune, float punch,
                    float subWarm, float pumpLen = 0.45f, float swing = 0.03f, float velFilter = 0.5f, int catchOct = 0)
{
    Params p;
    p.sub = sub; p.biss = biss; p.drive = drive; p.pump = pump; p.reso = reso; p.fBase = fBase; p.fEnv = fEnv;
    p.fDecay = fDecay; p.aDecay = aDecay; p.aSustain = aSustain; p.aRelease = aRelease; p.glide = glide;
    p.wave = wave; p.detune = detune; p.punch = punch; p.subWarm = subWarm; p.pumpLen = pumpLen; p.swing = swing;
    p.velFilter = velFilter; p.catchOct = catchOct;
    p.keyTrack = 0.3f; p.drift = 0.3f; p.subOct = 0;
    return p;
}

inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> list = []
    {
        std::vector<Preset> v {
            //                       line  sub   biss  drive pump  reso  fBase  fEnv  fDec  aDec aSus  aRel   glide wave  det   punch warm
            { "Help Dunkel",          0, make (0.85f, 0.66f, 0.35f, 0.60f, 0.35f, 280, 0.45f, 0.22f, 0.8f, 0.85f, 0.030f, 0.05f, 0.10f, 0.15f, 0.15f, 0.25f) },
            { "Faith Roller",         2, make (0.80f, 0.60f, 0.40f, 0.55f, 0.40f, 320, 0.55f, 0.12f, 0.3f, 0.40f, 0.020f, 0.04f, 0.00f, 0.20f, 0.10f, 0.20f, 0.40f, 0.05f) },
            { "Marido Sub",           3, make (0.95f, 0.40f, 0.25f, 0.50f, 0.25f, 220, 0.35f, 0.50f, 1.5f, 0.90f, 0.050f, 0.08f, 0.30f, 0.10f, 0.05f, 0.30f) },
            { "Knurr Rollend",        1, make (0.80f, 0.70f, 0.60f, 0.60f, 0.45f, 300, 0.40f, 0.18f, 0.6f, 0.70f, 0.030f, 0.05f, 0.55f, 0.25f, 0.10f, 0.25f) },
            { "Gummi Galopp",         4, make (0.80f, 0.55f, 0.30f, 0.50f, 0.55f, 260, 0.60f, 0.09f, 0.2f, 0.30f, 0.020f, 0.04f, 0.00f, 0.15f, 0.15f, 0.20f, 0.40f, 0.06f) },
            { "Kriecher",             5, make (0.85f, 0.60f, 0.45f, 0.55f, 0.30f, 300, 0.40f, 0.30f, 0.9f, 0.75f, 0.030f, 0.06f, 0.20f, 0.15f, 0.10f, 0.25f) },
            { "Acid Nacht",           6, make (0.70f, 0.70f, 0.50f, 0.45f, 0.78f, 240, 0.70f, 0.20f, 0.9f, 0.80f, 0.030f, 0.07f, 0.00f, 0.05f, 0.05f, 0.20f, 0.45f, 0.04f, 0.8f) },
            { "Dub Keller",           7, make (0.90f, 0.45f, 0.30f, 0.40f, 0.50f, 200, 0.50f, 0.35f, 0.5f, 0.50f, 0.080f, 0.05f, 0.40f, 0.20f, 0.10f, 0.30f, 0.50f) },
            { "Doppel Pump",          8, make (0.80f, 0.60f, 0.40f, 0.65f, 0.40f, 280, 0.55f, 0.10f, 0.25f, 0.35f, 0.020f, 0.04f, 0.70f, 0.15f, 0.15f, 0.20f, 0.40f, 0.05f) },
            { "Fallender Stein",      9, make (0.85f, 0.60f, 0.55f, 0.55f, 0.35f, 330, 0.45f, 0.20f, 0.7f, 0.70f, 0.030f, 0.06f, 0.15f, 0.20f, 0.35f, 0.25f) },
            { "Moll Walk",           10, make (0.80f, 0.62f, 0.35f, 0.50f, 0.30f, 300, 0.45f, 0.25f, 0.7f, 0.75f, 0.030f, 0.05f, 0.15f, 0.20f, 0.10f, 0.20f) },
            { "Hypno Rolle",         11, make (0.80f, 0.60f, 0.45f, 0.65f, 0.50f, 270, 0.60f, 0.07f, 0.15f, 0.20f, 0.015f, 0.03f, 0.10f, 0.15f, 0.10f, 0.20f, 0.40f, 0.05f) },
            { "Tiefer Halt",         12, make (1.00f, 0.35f, 0.25f, 0.55f, 0.30f, 230, 0.30f, 0.60f, 2.0f, 0.95f, 0.050f, 0.10f, 0.30f, 0.10f, 0.05f, 0.30f, 0.50f) },
            { "Peitsche",            13, make (0.80f, 0.65f, 0.60f, 0.55f, 0.55f, 260, 0.80f, 0.06f, 0.15f, 0.20f, 0.020f, 0.04f, 0.20f, 0.15f, 0.45f, 0.20f, 0.40f, 0.04f) },
        };
        for (size_t i = 0; i < v.size() && i < presetTrims().size(); ++i) v[i].p.trimDb = presetTrims()[i];
        return v;
    }();
    return list;
}
} // namespace nb
