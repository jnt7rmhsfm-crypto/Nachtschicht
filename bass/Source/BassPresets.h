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

/** Character: model 0 Moog, 1 Juno, 2 MS-20, 3 Sync, 4 FM, 5 Reese / filter 0 Ladder, 1 Cascade, 2 Bite, 3 SEM, 4 Bandpass, 5 Acid */
inline Params ch (Params p, int model, int filterType, float farbe, float pitchEnv = 0.0f, float pitchDecay = 0.08f, float chorus = 0.0f, float dreck = 0.0f, float bissHp = 110.0f)
{
    p.dreck = dreck; p.bissHp = bissHp; p.model = model; p.filterType = filterType; p.farbe = farbe; p.pitchEnv = pitchEnv; p.pitchDecay = pitchDecay; p.chorus = chorus;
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
            { "Bass House Knurr",  "Ice Oktave",      ch (make (0.70f, 0.85f, 0.80f, 0.55f, 0.55f, 360, 0.50f, 0.14f, 0.35f, 0.55f, 0.020f, 0.04f, 0.70f, 0.30f, 0.10f, 0.20f, 0.40f, 0.02f), 5, 0, 0.55f) },
            { "Rumble",            "Rumble 16tel",    make (0.90f, 0.45f, 0.40f, 0.70f, 0.30f, 220, 0.40f, 0.06f, 0.12f, 0.15f, 0.015f, 0.03f, 0.10f, 0.10f, 0.20f, 0.25f, 0.50f, 0.00f) },
            { "Tresillo Druck",    "Tresillo Halbton",make (0.85f, 0.65f, 0.50f, 0.55f, 0.40f, 290, 0.45f, 0.20f, 0.70f, 0.75f, 0.030f, 0.05f, 0.35f, 0.20f, 0.15f, 0.25f) },
            { "Pre-Kick Bombe",    "Pre-Kick Stoss",  ch (make (0.85f, 0.75f, 0.60f, 0.45f, 0.50f, 340, 0.60f, 0.09f, 0.20f, 0.30f, 0.020f, 0.04f, 0.50f, 0.20f, 0.35f, 0.20f, 0.40f, 0.00f), 4, 1, 0.45f, 12.0f, 0.02f) },

            // "Beat The Street" style: distorted offbeat sub held into the next kick, dirt reaching down to the fundamental
            { "Street Dreck",      "Street Offbeat",  ch (make (0.90f, 0.65f, 1.00f, 0.75f, 0.20f, 250, 0.20f, 0.30f, 0.45f, 0.25f, 0.030f, 0.04f, 0.00f, 0.10f, 0.10f, 0.60f, 0.35f, 0.00f), 4, 1, 0.15f, 0.0f, 0.08f, 0.0f, 0.50f, 40.0f) },
            { "Street Lang",       "Street Lang",     ch (make (0.90f, 0.55f, 1.00f, 0.50f, 0.35f, 300, 0.30f, 0.25f, 2.00f, 0.90f, 0.030f, 0.04f, 0.50f, 0.15f, 0.10f, 0.60f, 0.40f, 0.00f), 0, 2, 0.30f, 0.0f, 0.08f, 0.0f, 0.55f, 45.0f) },
            { "Street Knurr",      "Street Offbeat",  ch (make (0.90f, 0.60f, 1.00f, 0.70f, 0.35f, 300, 0.30f, 0.20f, 0.50f, 0.30f, 0.030f, 0.04f, 0.00f, 0.10f, 0.15f, 0.60f, 0.35f, 0.00f), 2, 2, 0.30f, 0.0f, 0.08f, 0.0f, 0.45f, 50.0f) },
            { "Street Rumpel",     "Street Offbeat",  ch (make (0.95f, 0.50f, 0.90f, 0.55f, 0.25f, 350, 0.25f, 0.30f, 2.00f, 0.90f, 0.030f, 0.04f, 0.00f, 0.10f, 0.25f, 0.70f, 0.40f, 0.00f), 5, 1, 0.30f, 0.0f, 0.08f, 0.0f, 0.40f, 45.0f) },

            // Modelled on Splice one-shots the user likes (harmonic profile + filter decay fitted offline)
            { "Splice Ends",       "Tresillo Halbton", ch (make (0.60f, 0.70f, 0.35f, 0.60f, 0.17f,  80, 0.67f, 0.60f, 1.90f, 0.45f, 0.030f, 0.04f, 0.20f, 0.60f, 0.20f, 0.22f), 5, 1, 1.00f, 0.0f, 0.08f, 0.0f, 0.03f, 135.0f) },
            { "Splice Tee",        "Rollend 3-3-2",   ch (make (0.70f, 1.00f, 0.00f, 0.60f, 0.08f,  86, 0.87f, 0.53f, 1.80f, 0.46f, 0.030f, 0.04f, 0.00f, 0.53f, 0.20f, 0.34f), 5, 3, 0.44f, 0.0f, 0.08f, 0.0f, 0.15f, 120.0f) },
            { "Splice Squeek",     "Lang und Tief",   ch (make (0.87f, 0.40f, 0.78f, 0.55f, 0.52f, 143, 1.00f, 1.50f, 1.60f, 0.46f, 0.030f, 0.05f, 0.81f, 0.60f, 0.20f, 0.00f), 1, 1, 0.97f, 0.0f, 0.08f, 0.0f, 0.00f, 30.0f) },
            { "Splice Squeek 2",   "Marido Gehalten", ch (make (0.87f, 0.45f, 0.70f, 0.55f, 0.45f, 160, 0.90f, 1.20f, 1.80f, 0.55f, 0.040f, 0.06f, 0.60f, 0.45f, 0.15f, 0.15f), 0, 0, 0.50f, 0.0f, 0.08f, 0.0f, 0.10f, 35.0f) },

            // Groovy
            { "Sonntag Funk",      "Funk Oktave",     ch (make (0.80f, 0.70f, 0.40f, 0.45f, 0.45f, 380, 0.55f, 0.15f, 0.40f, 0.50f, 0.030f, 0.04f, 0.30f, 0.15f, 0.10f, 0.20f, 0.40f, 0.08f), 1, 1, 0.45f, 0.0f, 0.08f, 0.6f), "Groovy" },
            { "Ice Riff Bass",     "Ice Riff",        ch (make (0.60f, 0.85f, 0.60f, 0.50f, 0.50f, 420, 0.60f, 0.12f, 0.25f, 0.40f, 0.020f, 0.03f, 0.50f, 0.25f, 0.10f, 0.20f, 0.40f, 0.03f), 2, 2, 0.45f), "Groovy" },
            { "Disco Gummi",       "Disco Walk",      ch (make (0.80f, 0.65f, 0.35f, 0.45f, 0.55f, 330, 0.65f, 0.10f, 0.20f, 0.30f, 0.020f, 0.04f, 0.15f, 0.15f, 0.10f, 0.20f, 0.40f, 0.06f), 1, 1, 0.2f, 0.0f, 0.08f, 0.3f), "Groovy" },
            { "Slap Moll",         "Slap Groove",     ch (make (0.75f, 0.75f, 0.50f, 0.45f, 0.45f, 400, 0.55f, 0.10f, 0.25f, 0.35f, 0.020f, 0.03f, 0.60f, 0.15f, 0.20f, 0.20f, 0.40f, 0.07f), 4, 0, 0.6f), "Groovy" },
            { "Slide Moll",        "Sliding Moll",    ch (make (0.80f, 0.70f, 0.45f, 0.50f, 0.60f, 300, 0.60f, 0.18f, 0.80f, 0.80f, 0.030f, 0.09f, 0.10f, 0.10f, 0.05f, 0.20f, 0.45f, 0.04f, 0.7f), 0, 5, 0.3f), "Groovy" },
            { "Ghost Groove",      "Ghost Funk",      ch (make (0.80f, 0.65f, 0.40f, 0.45f, 0.40f, 350, 0.50f, 0.12f, 0.30f, 0.40f, 0.020f, 0.04f, 0.25f, 0.15f, 0.10f, 0.20f, 0.40f, 0.08f), 1, 3, 0.6f, 0.0f, 0.08f, 0.4f), "Groovy" },

            // Add-ons: an extra instance that only drops in now and then
            { "Stab Ice",          "Ice Stoss",       ch (make (0.50f, 0.90f, 0.70f, 0.30f, 0.55f, 450, 0.70f, 0.10f, 0.18f, 0.20f, 0.030f, 0.04f, 0.50f, 0.25f, 0.10f, 0.20f, 0.40f, 0.00f, 0.5f, 1), 1, 1, 0.6f, 0.0f, 0.08f, 0.7f, 0.45f), "Add-ons" },
            { "Fill Knurr",        "Fill Abwaerts",   ch (make (0.70f, 0.80f, 0.60f, 0.30f, 0.50f, 380, 0.55f, 0.12f, 0.25f, 0.35f, 0.020f, 0.04f, 0.60f, 0.25f, 0.10f, 0.20f, 0.40f, 0.00f), 3, 0, 0.7f, 0.0f, 0.08f, 0.0f, 0.6f), "Add-ons" },
            { "Oktav Plopp",       "Oktav Pop",       ch (make (0.60f, 0.80f, 0.45f, 0.30f, 0.60f, 400, 0.75f, 0.06f, 0.12f, 0.10f, 0.020f, 0.03f, 0.20f, 0.15f, 0.30f, 0.20f, 0.40f, 0.00f, 0.5f, 1), 4, 1, 0.5f, 12.0f, 0.03f, 0.0f, 0.35f), "Add-ons" },
            { "Rise Slide",        "Slide Hoch",      ch (make (0.80f, 0.75f, 0.55f, 0.30f, 0.60f, 320, 0.40f, 0.40f, 1.00f, 0.90f, 0.040f, 0.12f, 0.30f, 0.20f, 0.00f, 0.20f), 5, 0, 0.6f, 0.0f, 0.08f, 0.0f, 0.5f), "Add-ons" },
            { "Fall Slide",        "Pitch Fall",      ch (make (0.80f, 0.75f, 0.55f, 0.30f, 0.55f, 340, 0.45f, 0.40f, 1.00f, 0.90f, 0.040f, 0.10f, 0.40f, 0.20f, 0.00f, 0.20f), 2, 2, 0.5f, 0.0f, 0.08f, 0.0f, 0.65f), "Add-ons" },
            { "Takt 8 Breaker",    "Takt 8 Breaker",  ch (make (0.80f, 0.75f, 0.70f, 0.40f, 0.50f, 330, 0.55f, 0.08f, 0.15f, 0.20f, 0.020f, 0.03f, 0.50f, 0.20f, 0.20f, 0.20f, 0.40f, 0.00f), 0, 5, 0.3f, 0.0f, 0.08f, 0.0f, 0.7f), "Add-ons" },
            { "Roll In",           "Roll Ins",        ch (make (0.85f, 0.65f, 0.50f, 0.40f, 0.45f, 300, 0.60f, 0.07f, 0.12f, 0.15f, 0.015f, 0.03f, 0.30f, 0.15f, 0.15f, 0.20f, 0.40f, 0.00f), 0, 4, 0.3f, 0.0f, 0.08f, 0.0f, 0.5f), "Add-ons" },
            { "Detroit Dreck",     "Detroit Eins",    ch (make (0.75f, 0.90f, 0.90f, 0.25f, 0.55f, 420, 0.55f, 0.16f, 0.35f, 0.40f, 0.030f, 0.03f, 0.80f, 0.35f, 0.25f, 0.40f, 0.40f, 0.00f), 2, 2, 0.65f, 0.0f, 0.08f, 0.0f, 0.9f), "Add-ons" },
            { "Eins Dreck",        "Dreck auf die Eins", ch (make (0.80f, 0.85f, 0.85f, 0.20f, 0.50f, 380, 0.60f, 0.20f, 0.45f, 0.50f, 0.040f, 0.03f, 0.70f, 0.30f, 0.35f, 0.40f, 0.40f, 0.00f), 0, 0, 0.3f, 7.0f, 0.04f, 0.0f, 0.85f), "Add-ons" },
            { "Zwischenraum Knurr","Zwischenraum",    ch (make (0.70f, 0.85f, 0.80f, 0.30f, 0.60f, 400, 0.60f, 0.10f, 0.20f, 0.25f, 0.020f, 0.03f, 0.75f, 0.30f, 0.20f, 0.35f, 0.40f, 0.03f), 3, 2, 0.8f, 0.0f, 0.08f, 0.0f, 0.75f), "Add-ons" },
            { "Detroit Antwort",   "Eins und Antwort",ch (make (0.75f, 0.85f, 0.85f, 0.25f, 0.55f, 360, 0.55f, 0.14f, 0.30f, 0.35f, 0.030f, 0.03f, 0.85f, 0.35f, 0.25f, 0.40f, 0.40f, 0.00f), 4, 0, 0.8f, 0.0f, 0.08f, 0.0f, 0.7f), "Add-ons" },
            { "Detroit Stoss",     "Detroit Stoss",   ch (make (0.70f, 0.90f, 0.95f, 0.30f, 0.65f, 440, 0.65f, 0.09f, 0.15f, 0.20f, 0.020f, 0.03f, 0.90f, 0.40f, 0.20f, 0.40f, 0.40f, 0.00f), 2, 1, 0.9f, 0.0f, 0.08f, 0.0f, 0.85f), "Add-ons" },
            { "Pre-Kick Donk",     "Pre-Kick Stab",   ch (make (0.60f, 0.85f, 0.45f, 0.30f, 0.40f, 500, 0.50f, 0.10f, 0.15f, 0.10f, 0.020f, 0.03f, 0.00f, 0.10f, 0.00f, 0.20f, 0.40f, 0.00f), 4, 1, 0.35f, 24.0f, 0.015f, 0.0f, 0.4f), "Add-ons" },
            { "Ghost Gummi",       "Ghost Antwort",   ch (make (0.70f, 0.80f, 0.35f, 0.30f, 0.70f, 300, 0.70f, 0.07f, 0.12f, 0.10f, 0.020f, 0.03f, 0.00f, 0.10f, 0.10f, 0.20f, 0.40f, 0.00f), 1, 1, 0.3f, 0.0f, 0.08f, 0.0f, 0.5f), "Add-ons" },
            { "Walk Reese",        "Turnaround Walk", ch (make (0.80f, 0.75f, 0.50f, 0.30f, 0.35f, 380, 0.40f, 0.30f, 0.80f, 0.80f, 0.040f, 0.05f, 0.00f, 0.10f, 0.00f, 0.20f, 0.40f, 0.00f), 5, 3, 0.45f, 0.0f, 0.08f, 0.3f, 0.55f), "Add-ons" },
            { "Echo Sync",         "Doppel Echo",     ch (make (0.65f, 0.85f, 0.55f, 0.30f, 0.50f, 420, 0.60f, 0.12f, 0.20f, 0.25f, 0.020f, 0.03f, 0.00f, 0.10f, 0.10f, 0.20f, 0.40f, 0.00f), 3, 4, 0.5f, 0.0f, 0.08f, 0.5f, 0.6f), "Add-ons" },
            { "Halbton Zucker",    "Halbton Zucken",  ch (make (0.70f, 0.80f, 0.55f, 0.35f, 0.55f, 380, 0.60f, 0.08f, 0.15f, 0.20f, 0.020f, 0.03f, 0.40f, 0.20f, 0.15f, 0.20f, 0.40f, 0.00f), 1, 3, 0.85f, 0.0f, 0.08f, 0.4f, 0.55f), "Add-ons" },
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
