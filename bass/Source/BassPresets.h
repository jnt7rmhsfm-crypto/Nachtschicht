#pragma once
// Curated dark tech house basses (references: TOBEHONEST "Help", Franky Rizardo "Faith" / "Marido Dansa").
// A preset never touches Cutoff: that knob belongs to your automation. It sets the filter's
// base instead, so Cutoff at 50 % sounds right for every preset.

#include <string>
#include <vector>
#include "BassCore.h"
#include "BassTrims.h"

namespace nb
{
struct Preset
{
    const char* name;
    const char* lineName;          // default bass line
    Params p;
    const char* category = "Tech House";
    int line = 0;                  // index into bassLines(), resolved from lineName
};

inline int lineIndex (const char* name)
{
    const auto& l = bassLines();
    for (size_t i = 0; i < l.size(); ++i) if (std::string (l[i].name) == name) return (int) i;
    return 0;
}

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
            { "Help Dunkel",          "Help Halbton", make (0.85f, 0.66f, 0.35f, 0.60f, 0.35f, 280, 0.45f, 0.22f, 0.8f, 0.85f, 0.030f, 0.05f, 0.10f, 0.15f, 0.15f, 0.25f) },
            { "Faith Roller",         "Faith Roll", make (0.80f, 0.60f, 0.40f, 0.55f, 0.40f, 320, 0.55f, 0.12f, 0.3f, 0.40f, 0.020f, 0.04f, 0.00f, 0.20f, 0.10f, 0.20f, 0.40f, 0.05f) },
            { "Marido Sub",           "Marido Gehalten", make (0.95f, 0.40f, 0.25f, 0.50f, 0.25f, 220, 0.35f, 0.50f, 1.5f, 0.90f, 0.050f, 0.08f, 0.30f, 0.10f, 0.05f, 0.30f) },
            { "Knurr Rollend",        "Rollend 3-3-2", make (0.80f, 0.70f, 0.60f, 0.60f, 0.45f, 300, 0.40f, 0.18f, 0.6f, 0.70f, 0.030f, 0.05f, 0.55f, 0.25f, 0.10f, 0.25f) },
            { "Gummi Galopp",         "Galopp", make (0.80f, 0.55f, 0.30f, 0.50f, 0.55f, 260, 0.60f, 0.09f, 0.2f, 0.30f, 0.020f, 0.04f, 0.00f, 0.15f, 0.15f, 0.20f, 0.40f, 0.06f) },
            { "Kriecher",             "Kriecher", make (0.85f, 0.60f, 0.45f, 0.55f, 0.30f, 300, 0.40f, 0.30f, 0.9f, 0.75f, 0.030f, 0.06f, 0.20f, 0.15f, 0.10f, 0.25f) },
            { "Acid Nacht",           "Acid Slide", make (0.70f, 0.70f, 0.50f, 0.45f, 0.78f, 240, 0.70f, 0.20f, 0.9f, 0.80f, 0.030f, 0.07f, 0.00f, 0.05f, 0.05f, 0.20f, 0.45f, 0.04f, 0.8f) },
            { "Dub Keller",           "Dub Stoss", make (0.90f, 0.45f, 0.30f, 0.40f, 0.50f, 200, 0.50f, 0.35f, 0.5f, 0.50f, 0.080f, 0.05f, 0.40f, 0.20f, 0.10f, 0.30f, 0.50f) },
            { "Doppel Pump",          "Doppel Bounce", make (0.80f, 0.60f, 0.40f, 0.65f, 0.40f, 280, 0.55f, 0.10f, 0.25f, 0.35f, 0.020f, 0.04f, 0.70f, 0.15f, 0.15f, 0.20f, 0.40f, 0.05f) },
            { "Fallender Stein",      "Tief Fallend", make (0.85f, 0.60f, 0.55f, 0.55f, 0.35f, 330, 0.45f, 0.20f, 0.7f, 0.70f, 0.030f, 0.06f, 0.15f, 0.20f, 0.35f, 0.25f) },
            { "Moll Walk",           "Moll Walk", make (0.80f, 0.62f, 0.35f, 0.50f, 0.30f, 300, 0.45f, 0.25f, 0.7f, 0.75f, 0.030f, 0.05f, 0.15f, 0.20f, 0.10f, 0.20f) },
            { "Hypno Rolle",         "Hypno 16tel", make (0.80f, 0.60f, 0.45f, 0.65f, 0.50f, 270, 0.60f, 0.07f, 0.15f, 0.20f, 0.015f, 0.03f, 0.10f, 0.15f, 0.10f, 0.20f, 0.40f, 0.05f) },
            { "Tiefer Halt",         "Sub Halten", make (1.00f, 0.35f, 0.25f, 0.55f, 0.30f, 230, 0.30f, 0.60f, 2.0f, 0.95f, 0.050f, 0.10f, 0.30f, 0.10f, 0.05f, 0.30f, 0.50f) },
            { "Peitsche",            "Peitsche", make (0.80f, 0.65f, 0.60f, 0.55f, 0.55f, 260, 0.80f, 0.06f, 0.15f, 0.20f, 0.020f, 0.04f, 0.20f, 0.15f, 0.45f, 0.20f, 0.40f, 0.04f) },
            // in the style of bass house drops (roll after the kick, stab before the next one)
            { "Like Ice Roller",   "Ice Roll",        make (0.85f, 0.75f, 0.65f, 0.60f, 0.45f, 300, 0.55f, 0.10f, 0.30f, 0.50f, 0.020f, 0.04f, 0.45f, 0.20f, 0.15f, 0.25f, 0.40f, 0.02f) },
            { "Bass House Knurr",  "Ice Oktave",      make (0.70f, 0.85f, 0.80f, 0.55f, 0.55f, 360, 0.50f, 0.14f, 0.35f, 0.55f, 0.020f, 0.04f, 0.70f, 0.30f, 0.10f, 0.20f, 0.40f, 0.02f) },
            { "Rumble",            "Rumble 16tel",    make (0.90f, 0.45f, 0.40f, 0.70f, 0.30f, 220, 0.40f, 0.06f, 0.12f, 0.15f, 0.015f, 0.03f, 0.10f, 0.10f, 0.20f, 0.25f, 0.50f, 0.00f) },
            { "Tresillo Druck",    "Tresillo Halbton",make (0.85f, 0.65f, 0.50f, 0.55f, 0.40f, 290, 0.45f, 0.20f, 0.70f, 0.75f, 0.030f, 0.05f, 0.35f, 0.20f, 0.15f, 0.25f) },
            { "Pre-Kick Bombe",    "Pre-Kick Stoss",  make (0.85f, 0.75f, 0.60f, 0.45f, 0.50f, 340, 0.60f, 0.09f, 0.20f, 0.30f, 0.020f, 0.04f, 0.50f, 0.20f, 0.35f, 0.20f, 0.40f, 0.00f) },

            // Groovy
            { "Sonntag Funk",      "Funk Oktave",     make (0.80f, 0.70f, 0.40f, 0.45f, 0.45f, 380, 0.55f, 0.15f, 0.40f, 0.50f, 0.030f, 0.04f, 0.30f, 0.15f, 0.10f, 0.20f, 0.40f, 0.08f), "Groovy" },
            { "Ice Riff Bass",     "Ice Riff",        make (0.60f, 0.85f, 0.60f, 0.50f, 0.50f, 420, 0.60f, 0.12f, 0.25f, 0.40f, 0.020f, 0.03f, 0.50f, 0.25f, 0.10f, 0.20f, 0.40f, 0.03f), "Groovy" },
            { "Disco Gummi",       "Disco Walk",      make (0.80f, 0.65f, 0.35f, 0.45f, 0.55f, 330, 0.65f, 0.10f, 0.20f, 0.30f, 0.020f, 0.04f, 0.15f, 0.15f, 0.10f, 0.20f, 0.40f, 0.06f), "Groovy" },
            { "Slap Moll",         "Slap Groove",     make (0.75f, 0.75f, 0.50f, 0.45f, 0.45f, 400, 0.55f, 0.10f, 0.25f, 0.35f, 0.020f, 0.03f, 0.60f, 0.15f, 0.20f, 0.20f, 0.40f, 0.07f), "Groovy" },
            { "Slide Moll",        "Sliding Moll",    make (0.80f, 0.70f, 0.45f, 0.50f, 0.60f, 300, 0.60f, 0.18f, 0.80f, 0.80f, 0.030f, 0.09f, 0.10f, 0.10f, 0.05f, 0.20f, 0.45f, 0.04f, 0.7f), "Groovy" },
            { "Ghost Groove",      "Ghost Funk",      make (0.80f, 0.65f, 0.40f, 0.45f, 0.40f, 350, 0.50f, 0.12f, 0.30f, 0.40f, 0.020f, 0.04f, 0.25f, 0.15f, 0.10f, 0.20f, 0.40f, 0.08f), "Groovy" },

            // Add-ons: an extra instance that only drops in now and then
            { "Stab Ice",          "Ice Stoss",       make (0.50f, 0.90f, 0.70f, 0.30f, 0.55f, 450, 0.70f, 0.10f, 0.18f, 0.20f, 0.030f, 0.04f, 0.50f, 0.25f, 0.10f, 0.20f, 0.40f, 0.00f, 0.5f, 1), "Add-ons" },
            { "Fill Knurr",        "Fill Abwaerts",   make (0.70f, 0.80f, 0.60f, 0.30f, 0.50f, 380, 0.55f, 0.12f, 0.25f, 0.35f, 0.020f, 0.04f, 0.60f, 0.25f, 0.10f, 0.20f, 0.40f, 0.00f), "Add-ons" },
            { "Oktav Plopp",       "Oktav Pop",       make (0.60f, 0.80f, 0.45f, 0.30f, 0.60f, 400, 0.75f, 0.06f, 0.12f, 0.10f, 0.020f, 0.03f, 0.20f, 0.15f, 0.30f, 0.20f, 0.40f, 0.00f, 0.5f, 1), "Add-ons" },
            { "Rise Slide",        "Slide Hoch",      make (0.80f, 0.75f, 0.55f, 0.30f, 0.60f, 320, 0.40f, 0.40f, 1.00f, 0.90f, 0.040f, 0.12f, 0.30f, 0.20f, 0.00f, 0.20f) , "Add-ons" },
            { "Fall Slide",        "Pitch Fall",      make (0.80f, 0.75f, 0.55f, 0.30f, 0.55f, 340, 0.45f, 0.40f, 1.00f, 0.90f, 0.040f, 0.10f, 0.40f, 0.20f, 0.00f, 0.20f) , "Add-ons" },
            { "Takt 8 Breaker",    "Takt 8 Breaker",  make (0.80f, 0.75f, 0.70f, 0.40f, 0.50f, 330, 0.55f, 0.08f, 0.15f, 0.20f, 0.020f, 0.03f, 0.50f, 0.20f, 0.20f, 0.20f, 0.40f, 0.00f), "Add-ons" },
            { "Roll In",           "Roll Ins",        make (0.85f, 0.65f, 0.50f, 0.40f, 0.45f, 300, 0.60f, 0.07f, 0.12f, 0.15f, 0.015f, 0.03f, 0.30f, 0.15f, 0.15f, 0.20f, 0.40f, 0.00f), "Add-ons" },
            { "Detroit Dreck",     "Detroit Eins",    make (0.75f, 0.90f, 0.90f, 0.25f, 0.55f, 420, 0.55f, 0.16f, 0.35f, 0.40f, 0.030f, 0.03f, 0.80f, 0.35f, 0.25f, 0.40f, 0.40f, 0.00f), "Add-ons" },
            { "Eins Dreck",        "Dreck auf die Eins", make (0.80f, 0.85f, 0.85f, 0.20f, 0.50f, 380, 0.60f, 0.20f, 0.45f, 0.50f, 0.040f, 0.03f, 0.70f, 0.30f, 0.35f, 0.40f, 0.40f, 0.00f), "Add-ons" },
            { "Zwischenraum Knurr","Zwischenraum",    make (0.70f, 0.85f, 0.80f, 0.30f, 0.60f, 400, 0.60f, 0.10f, 0.20f, 0.25f, 0.020f, 0.03f, 0.75f, 0.30f, 0.20f, 0.35f, 0.40f, 0.03f), "Add-ons" },
            { "Detroit Antwort",   "Eins und Antwort",make (0.75f, 0.85f, 0.85f, 0.25f, 0.55f, 360, 0.55f, 0.14f, 0.30f, 0.35f, 0.030f, 0.03f, 0.85f, 0.35f, 0.25f, 0.40f, 0.40f, 0.00f), "Add-ons" },
            { "Detroit Stoss",     "Detroit Stoss",   make (0.70f, 0.90f, 0.95f, 0.30f, 0.65f, 440, 0.65f, 0.09f, 0.15f, 0.20f, 0.020f, 0.03f, 0.90f, 0.40f, 0.20f, 0.40f, 0.40f, 0.00f), "Add-ons" },
            { "Halbton Zucker",    "Halbton Zucken",  make (0.70f, 0.80f, 0.55f, 0.35f, 0.55f, 380, 0.60f, 0.08f, 0.15f, 0.20f, 0.020f, 0.03f, 0.40f, 0.20f, 0.15f, 0.20f, 0.40f, 0.00f), "Add-ons" },
        };
        for (size_t i = 0; i < v.size(); ++i)
        {
            v[i].line = lineIndex (v[i].lineName);
            if (i < presetTrims().size()) v[i].p.trimDb = presetTrims()[i];
        }
        return v;
    }();
    return list;
}
} // namespace nb
