// Renders the prototype offline with the engine of the plugin. prototype <output dir> <bpm> <key 0-11> <seed> [more seeds]
// Writes for every seed: 4 grooves x 3 sounds as foundation, accents and both (.raw, stereo float, 48 kHz), the same notes as MIDI, and grooves.json.
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include "Engine.h"
#include "MidiFile.h"
#include "Patches.h"
#include "TechHouse.h"
using namespace nb2;
static constexpr int sr = 48000;
enum Part { Both, FoundationOnly, AccentsOnly };
static std::vector<float> render (const Pattern& pat, const Patch& sound, double bpm, int key, float swing, Part part)
{
    Engine e; e.prepare (sr); e.loops.publish (pat);
    Params f = sound.foundation, a = sound.accent; if (part == AccentsOnly) f.trimDb = -200;
    const double inc = bpm / 60 / sr; const int n = (int) std::lround (pat.bars * 4 / inc), block = 256;
    std::vector<float> l ((size_t) (2 * n + block)), r (l.size()), out;
    for (int pos = 0; pos < 2 * n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], block, f, { pos * inc, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, key, swing, part == FoundationOnly ? nullptr : &a);
    for (int i = n; i < 2 * n; ++i) { out.push_back (l[(size_t) i]); out.push_back (r[(size_t) i]); }      // second lap: loops without a seam
    return out;
}
int main (int argc, char** argv)
{
    if (argc < 5) return 1;
    const std::string dir = argv[1]; const double bpm = std::stod (argv[2]); const int key = std::stoi (argv[3]);
    const auto save = [&] (const std::string& name, const std::vector<float>& x) { std::ofstream (dir + "/" + name + ".raw", std::ios::binary).write ((const char*) x.data(), (std::streamsize) (x.size() * 4)); };
    const auto midi = [&] (const std::string& name, const Pattern& p, float swing) { const auto m = midiFileLayers (p, key, bpm, swing); std::ofstream (dir + "/" + name + ".mid", std::ios::binary).write ((const char*) m.data(), (std::streamsize) m.size()); };
    std::ofstream js (dir + "/grooves.json"); js << "["; bool first = true;
    for (int s = 4; s < argc; ++s) for (int fam = 0; fam < numFamilies; ++fam)
    {
        const auto g = TechHouse::make (std::stoull (argv[s]), fam); if (const char* b = TechHouse::broken (g)) { std::cerr << b << "\n"; return 2; }
        const std::string id = "seed" + std::string (argv[s]) + "_G" + std::to_string (fam + 1); const auto whole = arrange (g);
        midi (id, whole, g.swing);
        for (size_t k = 0; k < patches().size(); ++k) for (int part = 0; part < 3; ++part) save (id + "_S" + std::to_string (k + 1) + (part == 0 ? "" : part == 1 ? "_f" : "_a"), render (whole, patches()[k], bpm, key, g.swing, (Part) part));
        js << (first ? "" : ",") << "\n{\"id\":\"" << id << "\",\"family\":\"" << familyNames[fam] << "\",\"form\":\"" << g.form << "\",\"swing\":" << g.swing << ",\"root\":" << rootFor (lowestSemi (whole), key) << ",\"why\":["; first = false;
        for (size_t i = 0; i < g.why.size(); ++i) js << (i ? "," : "") << "\"" << g.why[i] << "\"";
        js << "],\"roles\":[";
        for (int role = 0; role < numRoles; ++role)
        {
            const std::string one (1, (char) ('A' + role)); const auto p = arrange (g, one); midi (id + "_" + one, p, g.swing);
            for (size_t k = 0; k < patches().size(); ++k) save (id + "_" + one + "_S" + std::to_string (k + 1), render (arrange (g, one + one), patches()[k], bpm, key, g.swing, Both));
            js << (role ? "," : "") << "["; for (size_t i = 0; i < p.notes.size(); ++i) { const auto& n = p.notes[i]; js << (i ? "," : "") << "[" << onTick (n, g.swing) << "," << n.length << "," << n.semi << "," << n.velocity << "," << n.layer << "]"; } js << "]";
        }
        js << "]}";
    }
    js << "\n]\n";
}
