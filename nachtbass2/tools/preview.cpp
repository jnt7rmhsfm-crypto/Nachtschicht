// Six drafts to agree on sound and groove before the generator changes. preview one <dir> | preview loops <dir>
// The sounds are own settings of this engine. From the references only ranges were taken (how many overtones,
// how long a note holds, how the filter closes), never notes, waveforms or a fitted copy.
#include <cstdio>
#include <string>
#include "Engine.h"
#include "MidiFile.h"
using namespace nb2;
static constexpr int sr = 48000;

static void wav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r)
{
    FILE* f = fopen (path.c_str(), "wb"); const uint32_t bytes = (uint32_t) l.size() * 8;
    const auto w = [&] (uint32_t v, int n) { fwrite (&v, (size_t) n, 1, f); };
    fwrite ("RIFF", 1, 4, f); w (36 + bytes, 4); fwrite ("WAVEfmt ", 1, 8, f); w (16, 4); w (3, 2); w (2, 2); w (sr, 4); w (sr * 8, 4); w (8, 2); w (32, 2); fwrite ("data", 1, 4, f); w (bytes, 4);
    for (size_t i = 0; i < l.size(); ++i) { fwrite (&l[i], 4, 1, f); fwrite (&r[i], 4, 1, f); }
    fclose (f);
}
static void bass (const Pattern& p, const Params& prm, double bpm, const std::string& path)
{
    Engine e; e.prepare (sr); e.loops.publish (p);
    const double inc = bpm / 60 / sr; const int n = (int) std::lround (p.bars * 4 / inc), block = 256;
    std::vector<float> l ((size_t) (2 * n + block)), r (l.size());
    for (int pos = 0; pos < 2 * n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], block, prm, { pos * inc, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, 0, 0);
    wav (path, { l.begin() + n, l.begin() + 2 * n }, { r.begin() + n, r.begin() + 2 * n });
}

struct Ev { int step, len, semi; float vel; bool glide = false; };
using Phrase = std::vector<Ev>;                                         // two bars, steps 0..31
struct Draft { const char* name; int sound; double bpm; Phrase a, b, turn; };   // form: a b a turn

static std::vector<Params> makeSounds()
{
    Params base; base.drift = 0.05f; base.detune = 0.05f; base.velFilter = 0.4f; base.aRelease = 0.05f; base.dynamics = 0.9f; base.pump = 0.55f; base.pumpLen = 0.4f; base.chorus = 0; base.dreck = 0; base.drive = 0.0f;
    std::vector<Params> v;
    { auto p = base; p.sub = 1.0f; p.biss = 0.16f; p.fBase = 60; p.fEnv = 0.25f; p.fDecay = 0.10f; p.reso = 0.05f; p.bissHp = 50; p.subWarm = 0; p.punch = 0.12f; p.aDecay = 1.5f; p.aSustain = 0.85f; v.push_back (p); }        // 0 clean sub
    { auto p = base; p.sub = 0.85f; p.biss = 0.75f; p.fBase = 75; p.fEnv = 0.62f; p.fDecay = 0.40f; p.reso = 0.10f; p.bissHp = 45; p.subWarm = 0; p.punch = 0.10f; p.aDecay = 1.2f; p.aSustain = 0.85f; v.push_back (p); }       // 1 round saw that closes
    { auto p = base; p.sub = 0.55f; p.biss = 1.0f; p.fBase = 220; p.fEnv = 0.10f; p.fDecay = 0.15f; p.reso = 0.35f; p.bissHp = 45; p.subWarm = 0.1f; p.detune = 0.1f; p.aDecay = 1.0f; p.aSustain = 0.85f; p.aRelease = 0.03f; v.push_back (p); }   // 2 dark and broad
    { auto p = base; p.sub = 0.5f; p.biss = 1.0f; p.model = 6; p.farbe = 0.0f; p.catchOct = 1; p.fBase = 130; p.fEnv = 0.45f; p.fDecay = 0.45f; p.reso = 0.05f; p.bissHp = 60; p.subWarm = 0; p.aDecay = 0.9f; p.aSustain = 0.7f; p.detune = 0; v.push_back (p); }     // 3 organ
    { auto p = base; p.sub = 0.85f; p.biss = 0.70f; p.fBase = 62; p.fEnv = 0.95f; p.fDecay = 0.16f; p.reso = 0.12f; p.bissHp = 45; p.subWarm = 0.1f; p.punch = 0.35f; p.aDecay = 1.0f; p.aSustain = 0.85f; v.push_back (p); }      // 4 knock with a low tail
    return v;
}

static const std::vector<Draft> drafts {
    // Offbeat Anchor: long offbeats, the last beat answers
    { "Offbeat Anchor, lang", 0, 126,
      { {2,2,0,1}, {6,2,0,.9f}, {10,2,0,1}, {14,2,0,.9f}, {18,2,0,1}, {22,2,0,.9f}, {26,2,3,.95f}, {29,1,0,.7f}, {30,2,-2,.9f} },
      { {2,2,0,1}, {6,2,0,.9f}, {10,2,0,1}, {14,2,0,.9f}, {18,2,0,1}, {22,2,0,.9f}, {26,2,-2,.95f}, {30,2,-5,1} },
      { {2,2,0,1}, {6,2,0,.9f}, {10,2,0,1}, {14,2,0,.9f}, {18,2,0,1}, {21,1,0,.6f}, {22,2,3,.9f}, {25,1,3,.6f}, {26,2,-2,.95f}, {28,2,-5,.9f}, {30,2,-2,1} } },
    // Offbeat Anchor with the one: a held note first, then the offbeats
    { "Offbeat Anchor, mit der Eins", 3, 128,
      { {0,4,0,1}, {6,3,0,.9f}, {10,3,3,.9f}, {13,2,0,.75f}, {16,4,0,1}, {22,2,0,.9f}, {24,2,0,.7f}, {26,3,-2,.95f}, {30,2,-2,.8f} },
      { {0,4,0,1}, {6,3,0,.9f}, {10,3,3,.9f}, {13,2,0,.75f}, {16,4,-4,1}, {22,2,-4,.9f}, {24,2,-4,.7f}, {26,3,-2,.95f}, {30,2,-2,.8f} },
      { {0,4,0,1}, {6,3,0,.9f}, {10,3,3,.9f}, {13,2,5,.75f}, {16,4,3,1}, {21,1,3,.6f}, {22,3,0,.9f}, {26,2,-2,.95f}, {28,2,-2,.75f}, {30,2,-5,.95f} } },
    // Ghost Roller: three held hits per bar, quiet sixteenths fill the way to the next one
    { "Ghost Roller", 2, 128,
      { {0,2,0,1}, {2,1,0,.4f}, {3,3,0,.95f}, {6,1,0,.4f}, {7,1,0,.45f}, {8,2,0,.9f}, {11,3,0,1}, {14,1,0,.45f}, {15,1,0,.55f}, {16,2,0,1}, {18,1,0,.4f}, {19,3,0,.95f}, {22,1,0,.4f}, {23,1,0,.45f}, {24,2,3,.9f}, {27,2,-2,1}, {29,1,-2,.5f}, {30,2,-2,.85f} },
      { {0,2,0,1}, {2,1,0,.4f}, {3,3,0,.95f}, {6,1,0,.4f}, {7,1,0,.45f}, {8,2,0,.9f}, {11,3,0,1}, {14,1,0,.45f}, {15,1,0,.55f}, {16,2,0,1}, {18,1,0,.4f}, {19,3,0,.95f}, {22,1,0,.4f}, {24,2,1,.95f}, {26,1,1,.45f}, {27,4,0,1} },
      { {0,2,0,1}, {2,1,0,.4f}, {3,3,0,.95f}, {6,1,0,.4f}, {7,1,0,.45f}, {8,2,0,.9f}, {11,3,0,1}, {14,1,0,.45f}, {15,1,0,.55f}, {16,2,0,1}, {19,2,3,.95f}, {22,2,5,.95f}, {24,1,3,.7f}, {25,2,0,.95f}, {27,2,-2,1}, {30,2,-5,.95f} } },
    // Late Push: the main note comes before the one and is held across it
    { "Late Push, gehalten", 1, 128,
      { {3,3,0,.95f}, {7,2,0,.8f}, {10,3,3,.9f}, {15,4,0,1}, {20,2,0,.75f}, {23,3,0,.9f}, {27,2,-2,.9f}, {31,4,0,1} },
      { {3,3,0,.95f}, {7,2,0,.8f}, {10,3,3,.9f}, {15,4,0,1}, {20,2,0,.75f}, {23,3,-4,.95f}, {27,3,-2,.95f}, {31,4,0,1} },
      { {3,3,0,.95f}, {7,2,0,.8f}, {10,3,3,.9f}, {15,4,5,1}, {20,2,3,.8f}, {22,2,0,.9f}, {25,2,-2,.95f}, {28,2,-5,.95f}, {31,4,0,1} } },
    // Late Push that slides: half step above, falls back into the root
    { "Late Push, mit Slide", 4, 129,
      { {0,3,0,1}, {5,1,0,.6f}, {7,3,0,.95f}, {12,2,0,.8f}, {15,1,1,.9f,true}, {16,4,0,1}, {23,3,0,.95f}, {28,1,12,.7f}, {30,2,0,.85f} },
      { {0,3,0,1}, {5,1,0,.6f}, {7,3,0,.95f}, {12,2,0,.8f}, {15,1,1,.9f,true}, {16,4,0,1}, {23,3,-2,.95f}, {27,1,-2,.6f}, {30,2,-1,.9f,true} },
      { {0,3,0,1}, {5,1,0,.6f}, {7,3,0,.95f}, {12,2,0,.8f}, {15,1,1,.9f,true}, {16,3,0,1}, {20,2,12,.75f}, {23,2,7,.85f}, {26,2,3,.9f}, {29,3,1,.95f,true} } },
    // One Gap: dense first half, beat four stays empty in every bar
    { "One Gap", 3, 127,
      { {0,2,0,1}, {2,2,0,.75f}, {5,2,0,.9f}, {7,1,0,.6f}, {8,3,3,.95f}, {16,2,0,1}, {18,2,0,.75f}, {21,2,0,.9f}, {23,1,0,.6f}, {24,3,-2,.95f} },
      { {0,2,0,1}, {2,2,0,.75f}, {5,2,0,.9f}, {7,1,0,.6f}, {8,3,3,.95f}, {16,2,0,1}, {18,2,0,.75f}, {21,2,5,.9f}, {23,1,5,.6f}, {24,3,3,.95f} },
      { {0,2,0,1}, {2,2,0,.75f}, {5,2,0,.9f}, {7,1,0,.6f}, {8,3,3,.95f}, {16,2,-4,1}, {18,2,-4,.75f}, {21,2,-2,.9f}, {23,1,-2,.6f}, {24,3,-2,.95f}, {30,1,-2,.7f}, {31,1,-1,.85f} } },
};

int main (int argc, char** argv)
{
    if (argc != 3) { printf ("usage: preview one|loops <dir>\n"); return 1; }
    const std::string dir = std::string (argv[2]) + "/"; const auto sounds = makeSounds();
    if (std::string (argv[1]) == "one")
    {
        for (size_t i = 0; i < sounds.size(); ++i) { Pattern p; p.bars = 1; p.notes = { { 4 * stepTicks, 3 * stepTicks } }; p.notes[0].velocity = 0.95f; auto s = sounds[i]; s.pump = 0; bass (p, s, 128, dir + std::to_string (i) + ".wav"); }
        return 0;
    }
    int no = 0;
    for (auto& d : drafts)
    {
        Pattern p; p.bars = 8; int at = 0;
        for (auto* ph : { &d.a, &d.b, &d.a, &d.turn }) { for (auto& e : *ph) { Note n; n.start = (at + e.step) * stepTicks; n.length = e.len * stepTicks; n.semi = e.semi; n.velocity = e.vel; n.accent = e.vel >= .95f; n.ghost = e.vel < .5f; n.glide = e.glide; p.notes.push_back (n); } at += 32; }
        const std::string name = "0" + std::to_string (++no);
        bass (p, sounds[(size_t) d.sound], d.bpm, dir + name + ".wav");
        const auto m = midiFile (p, 0, d.bpm); FILE* f = fopen ((dir + name + ".mid").c_str(), "wb"); fwrite (m.data(), 1, m.size(), f); fclose (f);
        printf ("%s;%g;%s\n", name.c_str(), d.bpm, d.name);
    }
}
