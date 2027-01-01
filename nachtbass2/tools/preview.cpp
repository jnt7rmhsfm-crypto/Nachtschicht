// Six drafts to agree on sound and groove before the generator changes. preview one <dir> | preview loops <dir> | preview round2|round3 <dir>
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

struct Ev { int step; double len; int semi; float vel; bool glide = false; };
using Phrase = std::vector<Ev>;                                         // two bars, steps 0..31
struct Draft { const char* name; int sound; double bpm; Phrase a, b, turn; };   // form: a b a turn

static std::vector<Params> makeSounds (float slide)
{
    Params base; base.drift = 0.05f; base.detune = 0.05f; base.velFilter = 0.4f; base.aRelease = 0.05f; base.dynamics = 0.9f; base.pump = 0.55f; base.pumpLen = 0.4f; base.chorus = 0; base.dreck = 0; base.glide = slide; base.drive = 0.0f;
    std::vector<Params> v;
    { auto p = base; p.sub = 1.0f; p.biss = 0.16f; p.fBase = 60; p.fEnv = 0.25f; p.fDecay = 0.10f; p.reso = 0.05f; p.bissHp = 50; p.subWarm = 0; p.punch = 0.12f; p.aDecay = 1.5f; p.aSustain = 0.85f; v.push_back (p); }        // 0 clean sub
    { auto p = base; p.sub = 0.85f; p.biss = 0.75f; p.fBase = 75; p.fEnv = 0.62f; p.fDecay = 0.40f; p.reso = 0.10f; p.bissHp = 45; p.subWarm = 0; p.punch = 0.10f; p.aDecay = 1.2f; p.aSustain = 0.85f; v.push_back (p); }       // 1 round saw that closes
    { auto p = base; p.sub = 0.55f; p.biss = 1.0f; p.fBase = 220; p.fEnv = 0.10f; p.fDecay = 0.15f; p.reso = 0.35f; p.bissHp = 45; p.subWarm = 0.1f; p.detune = 0.1f; p.aDecay = 1.0f; p.aSustain = 0.85f; p.aRelease = 0.03f; v.push_back (p); }   // 2 dark and broad
    { auto p = base; p.sub = 0.5f; p.biss = 1.0f; p.model = 6; p.farbe = 0.0f; p.catchOct = 1; p.fBase = 130; p.fEnv = 0.45f; p.fDecay = 0.45f; p.reso = 0.05f; p.bissHp = 60; p.subWarm = 0; p.aDecay = 0.9f; p.aSustain = 0.7f; p.detune = 0; v.push_back (p); }     // 3 organ
    { auto p = base; p.sub = 0.85f; p.biss = 0.70f; p.fBase = 62; p.fEnv = 0.95f; p.fDecay = 0.16f; p.reso = 0.12f; p.bissHp = 45; p.subWarm = 0.1f; p.punch = 0.35f; p.aDecay = 1.0f; p.aSustain = 0.85f; v.push_back (p); }      // 4 knock with a low tail
    { auto p = base; p.sub = 0.85f; p.biss = 0.55f; p.fBase = 70; p.fEnv = 0.55f; p.fDecay = 0.20f; p.reso = 0.1f; p.bissHp = 45; p.subWarm = 0.1f; p.punch = 0; p.pitchEnv = 6; p.pitchDecay = 0.045f; p.aDecay = 1.2f; p.aSustain = 0.85f; v.push_back (p); }          // 5 every note falls into its pitch
    { auto p = base; p.sub = 0.65f; p.biss = 1.0f; p.model = 6; p.farbe = 0.35f; p.catchOct = -1; p.fBase = 260; p.fEnv = 0.25f; p.fDecay = 0.25f; p.reso = 0.05f; p.bissHp = 70; p.subWarm = 0; p.punch = 0; p.detune = 0; p.pitchEnv = 1.2f; p.pitchDecay = 0.025f; p.aDecay = 1.5f; p.aSustain = 0.85f; v.push_back (p); }   // 6 organ with a fifth on top
    { auto p = base; p.sub = 0.8f; p.biss = 0.9f; p.model = 4; p.farbe = 0.10f; p.catchOct = 1; p.fBase = 220; p.fEnv = 0.25f; p.fDecay = 0.2f; p.reso = 0.05f; p.bissHp = 60; p.subWarm = 0; p.punch = 0; p.pitchEnv = 2; p.pitchDecay = 0.025f; p.aDecay = 0.5f; p.aSustain = 0.5f; v.push_back (p); }                       // 7 two clean octaves, short bend
    // 8..13: one set for draft 5. In draft 4 all layers carried the same sine an octave low and sounded alike; here each has its own register and movement
    { auto p = base; p.sub = 0.75f; p.biss = 0.9f; p.fBase = 70; p.fEnv = 0.75f; p.fDecay = 0.07f; p.reso = 0.15f; p.bissHp = 60; p.subWarm = 0; p.aDecay = 0.5f; p.aSustain = 0.5f; v.push_back (p); }                                              // 8 chop, clicks shut
    { auto p = base; p.sub = 0.25f; p.biss = 1.0f; p.wave = 0.3f; p.fBase = 165; p.fEnv = 0.10f; p.fDecay = 0.1f; p.reso = 0.40f; p.bissHp = 75; p.drive = 0.05f; p.detune = 0.1f; p.aDecay = 1.0f; p.aSustain = 0.8f; p.aRelease = 0.03f; v.push_back (p); }   // 9 dark and broad, hardly any sub
    { auto p = base; p.sub = 0.8f; p.biss = 0.9f; p.fBase = 80; p.fEnv = 0.85f; p.fDecay = 0.30f; p.reso = 0.15f; p.bissHp = 45; p.subWarm = 0; p.aDecay = 1.2f; p.aSustain = 0.85f; v.push_back (p); }                                                   // 10 falling, closes
    { auto p = base; p.sub = 0.75f; p.biss = 0.8f; p.model = 1; p.farbe = 0.5f; p.fBase = 230; p.fEnv = -0.40f; p.fDecay = 0.9f; p.reso = 0.4f; p.bissHp = 60; p.subWarm = 0; p.aDecay = 2.0f; p.aSustain = 0.95f; v.push_back (p); }                         // 11 pulled, opens slowly
    { auto p = base; p.sub = 0.8f; p.subOct = -1; p.biss = 0.9f; p.wave = 0.7f; p.fBase = 100; p.fEnv = 0.45f; p.fDecay = 0.12f; p.reso = 0.1f; p.bissHp = 50; p.subWarm = 0.1f; p.aDecay = 1.5f; p.aSustain = 0.9f; v.push_back (p); }                                      // 12 octave lower
    { auto p = base; p.sub = 0; p.biss = 1.0f; p.model = 6; p.farbe = 0; p.catchOct = 1; p.fBase = 130; p.fEnv = 0.4f; p.fDecay = 0.3f; p.reso = 0.05f; p.bissHp = 110; p.detune = 0; p.aDecay = 0.6f; p.aSustain = 0.6f; v.push_back (p); }              // 13 organ, no sub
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

// Round 2: chops (half a sixteenth, in groups) against long drawn notes that ring over the kick or slide into the next pitch
static const std::vector<Draft> round2 {
    { "Offbeat Anchor, Chops dann lang", 2, 128,
      { {2,.6,0,1}, {3,.5,0,.7f}, {6,.6,0,1}, {7,.5,0,.7f}, {10,.6,0,1}, {11,.5,3,.75f}, {13,.5,0,.7f}, {14,.6,0,1}, {18,5,0,1,true}, {23,5,3,.95f,true}, {28,2,0,.9f}, {30,.6,-2,.95f} },
      { {2,.6,0,1}, {3,.5,0,.7f}, {6,.6,0,1}, {7,.5,0,.7f}, {10,.6,0,1}, {11,.5,3,.75f}, {13,.5,0,.7f}, {14,.6,0,1}, {18,5,0,1,true}, {23,7,-5,1}, {30,.6,-2,.95f} },
      { {2,.6,0,1}, {3,.5,0,.7f}, {6,.6,0,1}, {7,.5,0,.7f}, {10,7,5,1,true}, {17,5,3,.95f,true}, {22,3,0,.95f}, {26,.6,0,1}, {27,.5,0,.7f}, {29,.5,-2,.8f}, {30,.6,-2,1}, {31,.5,-1,.85f} } },
    { "Ghost Roller, Dreier-Chops", 4, 128,
      { {0,.6,0,1}, {1,.5,0,.5f}, {2,.5,0,.6f}, {3,.6,0,.95f}, {5,.5,0,.5f}, {6,.6,0,.9f}, {8,7,0,1}, {16,.6,0,1}, {17,.5,0,.5f}, {18,.5,0,.6f}, {19,.6,0,.95f}, {21,.5,0,.5f}, {22,.6,3,.9f}, {24,7,-2,1} },
      { {0,.6,0,1}, {1,.5,0,.5f}, {2,.5,0,.6f}, {3,.6,0,.95f}, {5,.5,0,.5f}, {6,.6,0,.9f}, {8,7,0,1}, {16,.6,0,1}, {17,.5,0,.5f}, {18,.5,0,.6f}, {19,.6,0,.95f}, {22,3,1,.95f,true}, {25,6,0,1} },
      { {0,.6,0,1}, {1,.5,0,.5f}, {2,.5,0,.6f}, {3,.6,0,.95f}, {5,.5,0,.5f}, {6,.6,0,.9f}, {8,7,-4,1}, {16,6,-2,1}, {24,.6,0,1}, {25,.5,0,.6f}, {26,.6,3,.95f}, {27,.5,3,.6f}, {28,.6,-2,.95f}, {30,.6,-2,1}, {31,.5,-2,.7f} } },
    { "Late Push, lang gezogen", 1, 128,
      { {5,.6,0,.9f}, {6,.5,0,.7f}, {8,.6,0,.9f}, {10,.6,3,1}, {11,.5,0,.7f}, {13,.5,0,.8f}, {15,8,0,1}, {25,.5,0,.7f}, {26,.6,0,.95f}, {28,.6,-2,.9f}, {31,5.5,0,1} },
      { {5,.6,0,.9f}, {6,.5,0,.7f}, {8,.6,0,.9f}, {10,.6,3,1}, {11,.5,0,.7f}, {13,.5,0,.8f}, {15,6,3,1,true}, {21,5,0,1}, {28,.6,-2,.9f}, {29,.5,-2,.7f}, {31,5.5,0,1} },
      { {5,.6,0,.9f}, {6,.5,0,.7f}, {8,.6,0,.9f}, {10,.6,3,1}, {11,.5,3,.7f}, {13,.5,5,.8f}, {15,8,-4,1,true}, {23,5,-2,1}, {29,.5,-2,.8f}, {31,5.5,0,1} } },
    { "One Gap, Orgel-Chops und Slide", 3, 127,
      { {0,.6,0,1}, {2,.6,0,.9f}, {3,.5,0,.7f}, {5,.6,3,.95f}, {7,.6,0,.9f}, {16,6,0,1,true}, {22,5,-2,1}, {29,.5,-2,.7f}, {30,.6,-2,.9f} },
      { {0,.6,0,1}, {2,.6,0,.9f}, {3,.5,0,.7f}, {5,.6,3,.95f}, {7,.6,0,.9f}, {16,6,5,1,true}, {22,5,3,1}, {29,.5,0,.7f}, {30,.6,0,.9f} },
      { {0,.6,0,1}, {2,.6,0,.9f}, {3,.5,0,.7f}, {5,.6,3,.95f}, {7,.6,0,.9f}, {16,4,-4,1,true}, {20,8,-5,1}, {28,.6,-2,.9f}, {29,.5,-2,.7f}, {30,.6,-2,.95f}, {31,.5,-1,.8f} } },
};

// Round 3: what the reference songs have in common (a bend from above into the note, clean low partials, notes between the kicks)
static const std::vector<Draft> round3 {
    { "Late Push, fallender Bass", 5, 128,
      { {2,.8,0,.9f}, {5,2.6,0,1}, {10,.8,0,.9f}, {11,.7,0,.6f}, {13,2.6,0,1}, {18,.8,0,.9f}, {21,2.6,3,1}, {26,.8,0,.9f}, {27,.7,0,.6f}, {29,2.6,-2,1} },
      { {2,.8,0,.9f}, {5,2.6,0,1}, {10,.8,0,.9f}, {11,.7,0,.6f}, {13,2.6,0,1}, {18,.8,0,.9f}, {21,5.5,-4,1}, {29,2.6,-2,1} },
      { {2,.8,0,.9f}, {5,2.6,0,1}, {10,.8,0,.9f}, {11,.7,0,.6f}, {13,6,3,1,true}, {19,2.6,0,1}, {23,.8,0,.7f}, {25,2.6,-2,1}, {29,.8,-2,.7f}, {30,1.6,-5,1} } },
    { "Ghost Roller, Quint-Orgel mit Slide", 6, 130,
      { {1,1,0,.9f}, {2,1.6,0,1}, {5,1,0,.85f}, {6,1.6,0,1}, {9,1,0,.85f}, {10,1.6,3,1}, {13,2.6,0,1}, {17,1,0,.9f}, {18,1.6,0,1}, {21,2.6,5,1,true}, {24,3.5,0,.95f}, {30,1.6,-2,1} },
      { {1,1,0,.9f}, {2,1.6,0,1}, {5,1,0,.85f}, {6,1.6,0,1}, {9,1,0,.85f}, {10,1.6,3,1}, {13,2.6,0,1}, {17,1,-2,.9f}, {18,1.6,-2,1}, {21,7,0,1}, {30,1.6,-2,1} },
      { {1,1,0,.9f}, {2,1.6,0,1}, {5,1,0,.85f}, {6,1.6,0,1}, {9,1,0,.85f}, {10,1.6,3,1}, {13,2.6,0,1}, {17,5,7,1,true}, {22,5,0,1}, {29,.7,-2,.8f}, {30,1.6,-5,1} } },
    { "One Gap, kurzer Bend", 7, 128,
      { {0,1.5,0,1}, {3,.8,0,.9f}, {4,1.5,0,.9f}, {6,.8,3,.9f}, {7,1.5,0,1}, {16,1.5,0,1}, {19,.8,0,.9f}, {20,1.5,0,.9f}, {22,.8,-2,.9f}, {23,4.5,-5,1}, {30,1.5,-2,.95f} },
      { {0,1.5,0,1}, {3,.8,0,.9f}, {4,1.5,0,.9f}, {6,.8,3,.9f}, {7,1.5,0,1}, {16,1.5,-4,1}, {19,.8,-4,.9f}, {20,1.5,-4,.9f}, {22,.8,-2,.9f}, {23,4.5,-2,1}, {30,1.5,-2,.95f} },
      { {0,1.5,0,1}, {3,.8,0,.9f}, {4,1.5,0,.9f}, {6,.8,3,.9f}, {7,1.5,0,1}, {16,1.5,5,1}, {19,.8,3,.9f}, {20,1.5,0,.9f}, {23,1.5,-2,.95f}, {26,4.5,-5,1} } },
};

int main (int argc, char** argv)
{
    if (argc != 3) { printf ("usage: preview one|loops|round2|round3|score <dir>\n"); return 1; }
    const std::string dir = std::string (argv[2]) + "/"; const auto sounds = makeSounds (std::string (argv[1]) != "loops" ? 0.16f : 0.06f);
    if (std::string (argv[1]) == "one")
    {
        for (size_t i = 0; i < sounds.size(); ++i) { Pattern p; p.bars = 1; p.notes = { { 4 * stepTicks, 3 * stepTicks } }; p.notes[0].velocity = 0.95f; auto s = sounds[i]; s.pump = 0; bass (p, s, 128, dir + std::to_string (i) + ".wav"); }
        return 0;
    }
    if (std::string (argv[1]) == "score")          // parts from stdin: "part sound pitchEnv pitchDecay bpm bars", then "step len semi vel glide" lines, "end"
    {
        int part, sound, bars; float env, decay; double bpm;
        while (scanf (" part%d %d %f %f %lf %d", &part, &sound, &env, &decay, &bpm, &bars) == 6)
        {
            Pattern p; p.bars = bars; double step, len; int semi, glide; float vel;
            while (scanf (" %lf %lf %d %f %d", &step, &len, &semi, &vel, &glide) == 5) { Note n; n.start = (int) std::lround (step * stepTicks); n.length = (int) std::lround (len * stepTicks); n.semi = semi; n.velocity = vel; n.ghost = vel < .5f; n.glide = glide; p.notes.push_back (n); }
            if (scanf (" end") != 0) return 1;
            auto prm = sounds[(size_t) sound]; prm.pitchEnv = env; prm.pitchDecay = decay; bass (p, prm, bpm, dir + "part" + std::to_string (part) + ".wav");
        }
        return 0;
    }
    int no = 0;
    for (auto& d : std::string (argv[1]) == "round2" ? round2 : std::string (argv[1]) == "round3" ? round3 : drafts)
    {
        Pattern p; p.bars = 8; int at = 0;
        for (auto* ph : { &d.a, &d.b, &d.a, &d.turn }) { for (auto& e : *ph) { Note n; n.start = (at + e.step) * stepTicks; n.length = (int) std::lround (e.len * stepTicks); n.semi = e.semi; n.velocity = e.vel; n.accent = e.vel >= .95f; n.ghost = e.vel < .5f; n.glide = e.glide; p.notes.push_back (n); } at += 32; }
        const std::string name = "0" + std::to_string (++no);
        bass (p, sounds[(size_t) d.sound], d.bpm, dir + name + ".wav");
        const auto m = midiFile (p, 0, d.bpm); FILE* f = fopen ((dir + name + ".mid").c_str(), "wb"); fwrite (m.data(), 1, m.size(), f); fclose (f);
        printf ("%s;%g;%s\n", name.c_str(), d.bpm, d.name);
    }
}
