// Sound candidates for the sound rating: every sound alone in a phrase that suits it. candidates pool|make <dir> ...
// Writes note_XX.wav (one held C, no pump, for measuring) and phrase_XX.wav (six bars), prints "no;name;phrase".
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <string>
#include "Engine.h"
using namespace nb2;
static constexpr int sr = 48000;
static constexpr double bpm = 128;

static void render (const Pattern& p, const Params& prm, const std::string& path, double keep = 0)
{
    Engine e; e.prepare (sr); e.loops.publish (p);
    const double inc = bpm / 60 / sr; const int n = (int) std::lround (p.bars * 4 / inc), block = 256;
    std::vector<float> l ((size_t) (2 * n + block)), r (l.size());
    for (int pos = 0; pos < 2 * n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], block, prm, { pos * inc, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, 0, 0);
    FILE* f = fopen (path.c_str(), "wb"); const int end = keep > 0 ? n + (int) (keep * sr) : 2 * n; const uint32_t bytes = (uint32_t) (end - n) * 8;
    const auto w = [&] (uint32_t v, int k) { fwrite (&v, (size_t) k, 1, f); };
    fwrite ("RIFF", 1, 4, f); w (36 + bytes, 4); fwrite ("WAVEfmt ", 1, 8, f); w (16, 4); w (3, 2); w (2, 2); w (sr, 4); w (sr * 8, 4); w (8, 2); w (32, 2); fwrite ("data", 1, 4, f); w (bytes, 4);
    for (int i = n; i < end; ++i) { fwrite (&l[(size_t) i], 4, 1, f); fwrite (&r[(size_t) i], 4, 1, f); }
    fclose (f);
}

struct Ev { double step, len; int semi; float vel; bool glide = false; };
// two bars each. Kept plain on purpose: the sound is rated, not the line
static const std::vector<std::vector<Ev>> phrases {
    { {2,.8,0,1}, {3,.6,0,.6f}, {6,.8,0,.95f}, {10,.8,0,1}, {11,.6,0,.6f}, {14,.8,3,.95f}, {18,.8,0,1}, {19,.6,0,.6f}, {22,.8,0,.95f}, {26,.8,-2,1}, {27,.6,-2,.6f}, {30,.8,0,.95f} },   // 0 chops
    { {2,1.8,0,1}, {6,1.8,0,.9f}, {10,1.8,0,1}, {14,1.8,0,.9f}, {18,1.8,0,1}, {22,1.8,3,.9f}, {26,1.8,-2,1}, {30,1.8,0,.9f} },                                                            // 1 offbeats
    { {1,2.7,0,1}, {5,2.7,0,.9f}, {11,4.5,0,1}, {18,2.7,3,1}, {23,6.5,-2,1} },                                                                                                               // 2 held
    { {3,7,0,1}, {13,2.6,3,.95f,true}, {16,5,0,1}, {23,3,-2,.95f,true}, {26,5,0,1} },                                                                                                       // 3 long with slides
    { {3,1.5,0,1}, {7,2.7,0,1}, {13,2.7,0,.95f}, {19,1.5,0,1}, {23,2.7,3,1}, {29,2.7,-2,.95f} },                                                                                          // 4 before the kick
    { {1,.9,0,.8f}, {2,.9,0,1}, {3,.9,0,.6f}, {5,.9,0,.8f}, {6,.9,0,1}, {7,.9,3,.7f}, {9,.9,0,.8f}, {10,.9,0,1}, {13,2.6,0,1}, {17,.9,0,.8f}, {18,.9,0,1}, {19,.9,0,.6f}, {21,.9,0,.8f}, {22,.9,-2,1}, {25,3.5,0,1}, {30,.9,0,.9f} },   // 5 rolling
};
static const char* phraseNames[] { "Chops", "Offbeat", "gehalten", "lang mit Slide", "vor der Kick", "rollend" };

int main (int argc, char** argv)
{
    if (argc < 4) { printf ("usage: candidates pool <dir> <variants> | candidates make <dir> sound:variant ...\n"); return 1; }
    Params b; b.drift = 0.05f; b.detune = 0.05f; b.velFilter = 0.4f; b.aRelease = 0.04f; b.dynamics = 0.9f; b.pump = 0.5f; b.pumpLen = 0.4f; b.drive = 0; b.subWarm = 0; b.punch = 0; b.reso = 0.1f; b.bissHp = 50; b.aDecay = 1.2f; b.aSustain = 0.85f; b.glide = 0.14f;
    struct C { const char* name; int phrase; std::function<void (Params&)> set; };
    const std::vector<C> list {
        { "Reiner Sub", 2, [] (Params& p) { p.sub = 1; p.biss = .16f; p.fBase = 60; p.fEnv = .25f; p.punch = .12f; } },
        { "Sub mit Klick", 0, [] (Params& p) { p.sub = .8f; p.biss = .9f; p.fBase = 70; p.fEnv = .8f; p.fDecay = .06f; p.reso = .15f; p.bissHp = 60; p.aDecay = .5f; p.aSustain = .5f; } },
        { "Runder Pluck", 1, [] (Params& p) { p.sub = .75f; p.biss = .9f; p.fBase = 85; p.fEnv = .7f; p.fDecay = .18f; p.reso = .25f; } },
        { "Dunkel und breit", 5, [] (Params& p) { p.sub = .25f; p.biss = 1; p.wave = .3f; p.fBase = 165; p.fEnv = .1f; p.reso = .4f; p.bissHp = 75; p.drive = .05f; p.detune = .1f; p.aRelease = .03f; } },
        { "Hohle Rechteckwelle", 1, [] (Params& p) { p.sub = .2f; p.biss = 1; p.wave = 1; p.detune = 0; p.fBase = 210; p.fEnv = .2f; p.fDecay = .25f; p.reso = .1f; } },
        { "Haus-Orgel", 5, [] (Params& p) { p.sub = .35f; p.biss = 1; p.model = 6; p.farbe = .15f; p.fBase = 300; p.fEnv = .35f; p.fDecay = .3f; p.detune = 0; p.aDecay = .8f; p.aSustain = .6f; } },
        { "Hohe Orgel", 0, [] (Params& p) { p.sub = 0; p.biss = 1; p.model = 6; p.farbe = 0; p.catchOct = 1; p.fBase = 130; p.fEnv = .4f; p.fDecay = .3f; p.bissHp = 110; p.detune = 0; p.aDecay = .6f; p.aSustain = .6f; } },
        { "Helle Orgel", 1, [] (Params& p) { p.sub = .4f; p.biss = 1; p.model = 6; p.farbe = 1; p.catchOct = 1; p.fBase = 420; p.fEnv = .5f; p.fDecay = .25f; p.bissHp = 90; p.detune = 0; p.pitchEnv = 5; p.pitchDecay = .008f; p.aDecay = .6f; p.aSustain = .5f; } },
        { "Quint-Orgel", 5, [] (Params& p) { p.sub = .65f; p.biss = 1; p.model = 6; p.farbe = .35f; p.catchOct = -1; p.fBase = 260; p.fEnv = .25f; p.fDecay = .25f; p.bissHp = 70; p.detune = 0; p.pitchEnv = 1.2f; p.pitchDecay = .025f; } },
        { "Quint-Orgel dumpf", 3, [] (Params& p) { p.sub = .9f; p.biss = 1; p.model = 6; p.farbe = 0; p.catchOct = -1; p.fBase = 70; p.fEnv = .3f; p.fDecay = .5f; p.bissHp = 60; p.detune = 0; } },
        { "Fallender Ton", 4, [] (Params& p) { p.sub = .85f; p.biss = .55f; p.fBase = 75; p.fEnv = .6f; p.fDecay = .2f; p.pitchEnv = 6; p.pitchDecay = .045f; } },
        { "Tiefer Fall", 4, [] (Params& p) { p.sub = 1; p.biss = .5f; p.wave = .6f; p.fBase = 120; p.fEnv = .4f; p.fDecay = .12f; p.pitchEnv = 12; p.pitchDecay = .09f; } },
        { "Fall mit Biss", 4, [] (Params& p) { p.sub = .6f; p.biss = 1; p.fBase = 150; p.fEnv = .6f; p.fDecay = .16f; p.reso = .45f; p.pitchEnv = 5; p.pitchDecay = .05f; } },
        { "Zwei Oktaven", 0, [] (Params& p) { p.sub = .8f; p.biss = .9f; p.model = 4; p.farbe = .1f; p.catchOct = 1; p.fBase = 220; p.fEnv = .25f; p.bissHp = 60; p.detune = 0; p.pitchEnv = 2; p.pitchDecay = .025f; p.aDecay = .5f; p.aSustain = .5f; } },
        { "Oktave tiefer", 2, [] (Params& p) { p.sub = .8f; p.subOct = -1; p.biss = .9f; p.wave = .4f; p.fBase = 110; p.fEnv = .45f; p.fDecay = .18f; p.subWarm = .2f; p.aDecay = 1.5f; } },
        { "Holz-Klopfer", 0, [] (Params& p) { p.sub = .6f; p.biss = 1; p.model = 4; p.farbe = .9f; p.fBase = 700; p.fEnv = .2f; p.fDecay = .05f; p.detune = 0; p.pitchEnv = 9; p.pitchDecay = .012f; p.aDecay = .3f; p.aSustain = .25f; } },
        { "Weicher FM-Bass", 2, [] (Params& p) { p.sub = .3f; p.biss = 1; p.model = 4; p.farbe = .45f; p.fBase = 500; p.fEnv = .2f; p.fDecay = .5f; p.detune = 0; } },
        { "Öffnet sich langsam", 3, [] (Params& p) { p.sub = .7f; p.biss = .85f; p.model = 1; p.farbe = .5f; p.fBase = 260; p.fEnv = -.45f; p.fDecay = 1.1f; p.reso = .4f; p.bissHp = 60; p.aDecay = 2; p.aSustain = .95f; } },
        { "Schliesst sich langsam", 3, [] (Params& p) { p.sub = .7f; p.biss = .95f; p.fBase = 80; p.fEnv = .75f; p.fDecay = .9f; p.reso = .3f; p.aDecay = 2; p.aSustain = .95f; } },
        { "Schwebender Dreiklang-Saw", 2, [] (Params& p) { p.sub = .6f; p.biss = 1; p.model = 5; p.farbe = .7f; p.fBase = 150; p.fEnv = .2f; p.fDecay = .4f; p.reso = .1f; p.bissHp = 90; p.aDecay = 2; p.aSustain = .95f; } },
        { "Schmaler Puls", 5, [] (Params& p) { p.sub = .5f; p.biss = 1; p.model = 1; p.farbe = .95f; p.fBase = 260; p.fEnv = .3f; p.fDecay = .12f; p.reso = .2f; p.bissHp = 70; } },
        { "Gummi", 5, [] (Params& p) { p.sub = .6f; p.biss = .9f; p.fBase = 90; p.fEnv = .9f; p.fDecay = .1f; p.reso = .75f; p.bissHp = 70; } },
        { "Acid sauber", 3, [] (Params& p) { p.sub = .5f; p.biss = .9f; p.filterType = 5; p.fBase = 140; p.fEnv = .7f; p.fDecay = .2f; p.reso = .7f; p.bissHp = 70; } },
        { "Warm angezerrt", 1, [] (Params& p) { p.sub = .7f; p.biss = .8f; p.fBase = 130; p.fEnv = .4f; p.fDecay = .2f; p.drive = .5f; p.subWarm = .6f; } },
        { "Knurren", 4, [] (Params& p) { p.sub = .7f; p.biss = .8f; p.model = 2; p.farbe = .35f; p.filterType = 1; p.fBase = 190; p.fEnv = .35f; p.fDecay = .2f; p.reso = .2f; p.drive = .25f; p.bissHp = 80; } },
        { "Bandpass-Nase", 1, [] (Params& p) { p.sub = .7f; p.biss = 1; p.filterType = 4; p.fBase = 230; p.fEnv = .3f; p.fDecay = .15f; p.reso = .5f; p.bissHp = 90; } },
        { "Kurzer Stoss", 0, [] (Params& p) { p.sub = .9f; p.biss = .9f; p.wave = .5f; p.fBase = 300; p.fEnv = .3f; p.fDecay = .05f; p.reso = .1f; p.punch = .5f; p.aDecay = .22f; p.aSustain = .05f; } },
        { "Sync-Kante", 4, [] (Params& p) { p.sub = .7f; p.biss = .8f; p.model = 3; p.farbe = .35f; p.fBase = 230; p.fEnv = .35f; p.fDecay = .18f; p.reso = .15f; p.bissHp = 80; } },
    };
    // variant 0 is the sound as written; every other number moves its controls within limits, always the same way for the same number
    const auto vary = [] (Params& p, int sound, int variant)
    {
        if (variant == 0) return;
        uint32_t x = (uint32_t) (sound * 7919 + variant * 104729 + 1);
        const auto r = [&] { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (float) (x >> 8) / 8388608.0f - 1.0f; };   // -1..1
        for (int i = 0; i < 8; ++i) r();
        p.sub = std::clamp (p.sub * (0.75f + 0.45f * r()), 0.0f, 1.0f); p.biss = std::clamp (p.biss * (0.9f + 0.3f * r()), 0.0f, 1.0f);
        p.fBase *= std::exp2 (1.3f * r()); p.fEnv = std::clamp (p.fEnv + 0.35f * r(), -0.6f, 1.0f); p.fDecay *= std::exp2 (1.2f * r());
        p.reso = std::clamp (p.reso + 0.25f * r(), 0.0f, 0.8f); p.farbe = std::clamp (p.farbe + 0.3f * r(), 0.0f, 1.0f); p.bissHp = std::clamp (p.bissHp * std::exp2 (0.7f * r()), 40.0f, 140.0f);
        if (p.model == 0 || p.model == 5) p.wave = std::clamp (p.wave + 0.35f * r(), 0.0f, 1.0f);
        p.aDecay *= std::exp2 (1.3f * r()); p.aSustain = std::clamp (p.aSustain + 0.35f * r(), 0.05f, 1.0f); p.pitchEnv *= 1.0f + 0.5f * r(); p.pitchDecay *= 1.0f + 0.4f * r();
    };
    const std::string dir = std::string (argv[2]) + "/", mode = argv[1];
    struct Pick { int sound, variant; };
    std::vector<Pick> picks;
    if (mode == "pool") for (int i = 0; i < (int) list.size(); ++i) for (int v = 0; v < std::atoi (argv[3]); ++v) picks.push_back ({ i, v });
    else for (int i = 3; i < argc; ++i) { Pick k {}; if (sscanf (argv[i], "%d:%d", &k.sound, &k.variant) == 2) picks.push_back (k); }
    for (size_t i = 0; i < picks.size(); ++i)
    {
        const auto& c = list[(size_t) picks[i].sound];
        Params p = b; c.set (p); vary (p, picks[i].sound, picks[i].variant);
        const std::string no = mode == "pool" ? std::to_string (picks[i].sound) + "_" + std::to_string (picks[i].variant) : (i < 9 ? "0" : "") + std::to_string (i + 1);
        Params q = p; q.pump = 0; Pattern one; one.bars = 1; one.notes = { { 0, 3 * stepTicks } }; one.notes[0].velocity = .95f; render (one, q, dir + "note_" + no + ".wav", mode == "pool" ? 0.35 : 0);
        if (mode != "pool")
        {
            Pattern ph; ph.bars = 6;
            for (int r = 0; r < 3; ++r) for (auto& e : phrases[(size_t) c.phrase]) { Note n; n.start = (int) std::lround ((r * 32 + e.step) * stepTicks); n.length = (int) std::lround (e.len * stepTicks); n.semi = e.semi; n.velocity = e.vel; n.glide = e.glide; ph.notes.push_back (n); }
            render (ph, p, dir + "phrase_" + no + ".wav");
        }
        printf ("%s;%s;%s\n", no.c_str(), c.name, phraseNames[c.phrase]);
    }
}
