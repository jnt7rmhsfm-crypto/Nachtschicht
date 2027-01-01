#pragma once
// The first ten checked sounds. Starting values come from own v5 presets (no sample-fitted copies).
// A sound never sets key or cutoff: key is a project setting, cutoff belongs to the automation.
// ring: how long it sings (0 short, 1 medium, 2 long). The generator matches it to the length of the notes.
#include <vector>
#include "Synth.h"
#include "SoundTrims.h"

namespace nb2
{
struct Sound { const char* name; int ring; Params p; };

inline Params make (float sub, float biss, float drive, float pump, float reso, float fBase, float fEnv, float fDecay,
                    float aDecay, float aSustain, float aRelease, float glide, float wave, float detune, float punch,
                    float subWarm, float pumpLen, float /*swing*/, float velFilter = 0.5f, int catchOct = 0)
{
    Params p;
    p.sub = sub; p.biss = biss; p.drive = drive; p.pump = pump; p.reso = reso; p.fBase = fBase; p.fEnv = fEnv;
    p.fDecay = fDecay; p.aDecay = aDecay; p.aSustain = aSustain; p.aRelease = aRelease; p.glide = glide;
    p.wave = wave; p.detune = detune; p.punch = punch; p.subWarm = subWarm; p.pumpLen = pumpLen;
    p.velFilter = velFilter; p.catchOct = catchOct;
    return p;
}
inline Params ch (Params p, int model, int filterType, float farbe, float pitchEnv, float pitchDecay, float chorus, float dreck, float bissHp)
{
    p.model = model; p.filterType = filterType; p.farbe = farbe; p.pitchEnv = pitchEnv; p.pitchDecay = pitchDecay;
    p.chorus = chorus; p.dreck = dreck; p.bissHp = bissHp;
    return p;
}
inline Params kt (Params p, float keyTrack, float velFilter, float drift) { p.keyTrack = keyTrack; p.velFilter = velFilter; p.drift = drift; return p; }

inline const std::vector<Sound>& sounds()
{
    static const std::vector<Sound> list = []
    {
        std::vector<Sound> v {
            { "Cellar", 1, kt (ch (make (0.90f, 0.80f, 0.70f, 0.60f, 0.25f, 160, 0.65f, 0.13f, 0.28f, 0.35f, 0.030f, 0.05f, 0.35f, 0.30f, 0.30f, 0.50f, 0.40f, 0.03f), 0, 1, 0.30f, 7.0f, 0.025f, 0.0f, 0.38f, 55.0f), 0.40f, 0.50f, 0.15f) },
            { "Grit Roller", 0, kt (ch (make (0.85f, 0.85f, 0.8f, 0.6f, 0.3f, 120, 0.8f, 0.11f, 0.3f, 0.35f, 0.025f, 0.04f, 0.6f, 0.25f, 0.2f, 0.5f, 0.4f, 0.04f), 2, 2, 0.35f, 5.0f, 0.015f, 0.0f, 0.42f, 50.0f), 0.4f, 0.6f, 0.15f) },
            { "Deep Rubber", 1, kt (ch (make (0.85f, 0.75f, 0.35f, 0.55f, 0.55f, 95, 0.95f, 0.09f, 0.25f, 0.25f, 0.025f, 0.04f, 0.1f, 0.15f, 0.1f, 0.25f, 0.4f, 0.05f), 0, 0, 0.3f, 0.0f, 0.08f, 0.0f, 0.06f, 70.0f), 0.5f, 0.6f, 0.1f) },
            { "Wood", 0, kt (ch (make (0.7f, 0.95f, 0.35f, 0.5f, 0.2f, 70, 1.0f, 0.1f, 0.3f, 0.05f, 0.06f, 0.02f, 0.1f, 0.05f, 0.1f, 0.25f, 0.4f, 0.05f), 1, 2, 0.45f, 12.0f, 0.02f, 0.0f, 0.05f, 45.0f), 0.2f, 0.4f, 0.08f) },
            { "Slow Beat", 2, kt (ch (make (0.75f, 0.9f, 0.5f, 0.6f, 0.2f, 100, 0.6f, 0.5f, 1.5f, 0.8f, 0.04f, 0.06f, 0.1f, 0.3f, 0.05f, 0.35f, 0.45f, 0.02f), 5, 1, 0.65f, 0.0f, 0.08f, 0.0f, 0.2f, 70.0f), 0.4f, 0.4f, 0.15f) },
            { "Dark Organ", 1, kt (ch (make (0.8f, 0.85f, 0.45f, 0.55f, 0.2f, 120, 0.6f, 0.28f, 0.45f, 0.55f, 0.04f, 0.03f, 0.6f, 0.25f, 0.0f, 0.5f, 0.45f, 0.03f), 6, 0, 0.85f, 7.0f, 0.008f, 0.0f, 0.22f, 55.0f), 0.4f, 0.4f, 0.1f) },
            { "Short Push", 0, kt (ch (make (0.85f, 0.85f, 0.7f, 0.55f, 0.3f, 130, 1.0f, 0.07f, 0.28f, 0.28f, 0.025f, 0.03f, 0.4f, 0.2f, 0.10f, 0.45f, 0.4f, 0.04f), 0, 2, 0.3f, 0.0f, 0.08f, 0.0f, 0.35f, 50.0f), 0.4f, 0.6f, 0.1f) },
            { "Round Knock", 0, kt (ch (make (0.8f, 0.85f, 0.3f, 0.6f, 0.1f, 200, 0.8f, 0.07f, 0.18f, 0.15f, 0.025f, 0.03f, 0.0f, 0.1f, 0.1f, 0.35f, 0.4f, 0.05f), 4, 1, 0.45f, 7.0f, 0.012f, 0.0f, 0.1f, 45.0f), 0.5f, 0.6f, 0.08f) },
            { "Metal Dirt", 1, kt (ch (make (0.85f, 0.85f, 0.95f, 0.60f, 0.45f, 320, 0.40f, 0.14f, 0.35f, 0.45f, 0.025f, 0.03f, 0.50f, 0.35f, 0.20f, 0.50f, 0.40f, 0.05f), 2, 2, 0.95f, 0.0f, 0.08f, 0.0f, 0.55f, 90.0f), 0.40f, 0.60f, 0.15f) },
            { "Hollow", 2, kt (ch (make (0.75f, 0.90f, 0.20f, 0.50f, 0.15f, 300, 0.25f, 0.40f, 1.50f, 0.90f, 0.035f, 0.04f, 1.0f, 0.0f, 0.05f, 0.25f, 0.45f, 0.03f), 0, 1, 0.30f, 0.0f, 0.08f, 0.0f, 0.05f, 45.0f), 0.60f, 0.40f, 0.08f) },
        };
        for (size_t i = 0; i < v.size(); ++i) v[i].p.trimDb = soundTrims[i];
        return v;
    }();
    return list;
}
} // namespace nb2
