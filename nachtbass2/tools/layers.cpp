// Renders single layers of a layered sound from a text on stdin. layers <dir>
//   layer <name> <bars> <bpm> <swing> / set <parameter> <value> / note <step> <len> <semi> <vel> <glide> / end
#include <cstdio>
#include <iostream>
#include <map>
#include <string>
#include "Engine.h"
using namespace nb2;
static constexpr int sr = 48000;
static bool set (Params& p, const std::string& k, float v)
{
    const std::map<std::string, float*> f { { "sub", &p.sub }, { "biss", &p.biss }, { "drive", &p.drive }, { "reso", &p.reso }, { "fBase", &p.fBase }, { "fEnv", &p.fEnv }, { "fDecay", &p.fDecay }, { "velFilter", &p.velFilter },
        { "aDecay", &p.aDecay }, { "aSustain", &p.aSustain }, { "aRelease", &p.aRelease }, { "glide", &p.glide }, { "wave", &p.wave }, { "detune", &p.detune }, { "punch", &p.punch }, { "drift", &p.drift }, { "subWarm", &p.subWarm },
        { "farbe", &p.farbe }, { "pitchEnv", &p.pitchEnv }, { "pitchDecay", &p.pitchDecay }, { "chorus", &p.chorus }, { "bissHp", &p.bissHp }, { "dynamics", &p.dynamics } };
    const std::map<std::string, int*> i { { "catchOct", &p.catchOct }, { "subOct", &p.subOct }, { "model", &p.model }, { "filterType", &p.filterType } };
    if (f.count (k)) { *f.at (k) = v; return true; }
    if (i.count (k)) { *i.at (k) = (int) v; return true; }
    return false;
}
int main (int argc, char** argv)
{
    if (argc != 2) return 1;
    std::string word, name; Params p; Pattern pat; double bpm = 128; float swing = 0;
    while (std::cin >> word)
    {
        if (word == "layer") { p = {}; p.pump = 0; p.chorus = 0; p.drift = 0.05f; pat = {}; std::cin >> name >> pat.bars >> bpm >> swing; }
        else if (word == "set") { std::string k; float v; std::cin >> k >> v; if (! set (p, k, v)) { fprintf (stderr, "unknown parameter %s\n", k.c_str()); return 1; } }
        else if (word == "note") { double s, l; int semi, glide; float v; std::cin >> s >> l >> semi >> v >> glide; Note n; n.start = (int) std::lround (s * stepTicks); n.length = (int) std::lround (l * stepTicks); n.semi = semi; n.velocity = v; n.glide = glide; pat.notes.push_back (n); }
        else if (word == "end")
        {
            Engine e; e.prepare (sr); e.loops.publish (pat);
            const double inc = bpm / 60 / sr; const int n = (int) std::lround (pat.bars * 4 / inc), block = 256;
            std::vector<float> l ((size_t) (2 * n + block)), r (l.size());
            for (int pos = 0; pos < 2 * n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], block, p, { pos * inc, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, 0, swing);
            FILE* f = fopen ((std::string (argv[1]) + "/" + name + ".raw").c_str(), "wb");
            for (int i = n; i < 2 * n; ++i) { fwrite (&l[(size_t) i], 4, 1, f); fwrite (&r[(size_t) i], 4, 1, f); }
            fclose (f);
        }
    }
}
