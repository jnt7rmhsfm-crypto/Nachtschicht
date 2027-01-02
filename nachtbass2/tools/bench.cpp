// Test bench: one sequence for every sound, ours and external ones. bench <output dir> <seed> <key 0-11> <bpm>
// Bars 1-8 probe one sound (long, short, velocity, register, fast notes). Then four grooves with A B C D, one empty bar before each,
// and a last note that proves the tempo. Foundation and accents are two sequences with the same layout.
#include <cstdio>
#include <fstream>
#include <iostream>
#include "Engine.h"
#include "MidiFile.h"
#include "Patches.h"
#include "TechHouse.h"
using namespace nb2;
constexpr int probeBars = 8, grooveBars = 8, totalBars = probeBars + 4 * (grooveBars + 1) + 2, sr = 48000;

static Pattern probe (int layer)
{
    Pattern p; p.bars = totalBars; const int up = layer * 12;
    const auto add = [&] (int bar, int step, double steps, int semi, int velocity) { Note n; n.start = bar * barTicks + step * stepTicks; n.length = (int) (steps * stepTicks); n.semi = semi + up; n.velocity = (float) velocity / 127; n.layer = layer; p.notes.push_back (n); };
    add (0, 0, 8, 0, 100);                                                                     // long
    for (int i = 0; i < 4; ++i) add (1, i * 4, 1, 0, 100);                                     // short
    const int vel[] { 127, 96, 64, 40 }; for (int i = 0; i < 4; ++i) add (2, i * 4, 2, 0, vel[i]);
    const int semi[] { -5, 0, 3, 7 }; for (int i = 0; i < 4; ++i) add (3, i * 4, 2, semi[i], 100);      // register of the grooves
    for (int i = 0; i < 8; ++i) add (4, i, .7, 0, 100);                                        // fast
    add (5, 0, 8, 7, 100);
    add (totalBars - 1, 0, 2, 0, 100);                                                         // tempo proof, after an empty bar
    return p;
}
int main (int argc, char** argv)
{
    if (argc < 5) return 1;
    const std::string dir = argv[1]; const uint64_t seed = std::stoull (argv[2]); const int key = std::stoi (argv[3]); const double bpm = std::stod (argv[4]);
    Pattern both; both.bars = totalBars; for (int layer : { 0, 1 }) { const auto p = probe (layer); both.notes.insert (both.notes.end(), p.notes.begin(), p.notes.end()); }
    std::ofstream js (dir + "/sequence.json"); js << "{\"bars\":" << totalBars << ",\"root\":" << rootFor (-5, key) << ",\"grooves\":[";
    for (int f = 0; f < numFamilies; ++f)
    {
        const auto g = TechHouse::make (seed, f); if (const char* b = TechHouse::broken (g)) { std::cerr << b << "\n"; return 2; }
        const int at = probeBars + f * (grooveBars + 1) + 1; auto p = arrange (g, "ABCD");
        for (auto n : p.notes) { n.micro += onTick (n, g.swing) - onTick (n, 0); n.start += at * barTicks; n.glide = n.glide && n.start < (at + grooveBars) * barTicks - stepTicks; both.notes.push_back (n); }
        js << (f ? "," : "") << "{\"family\":\"" << familyNames[f] << "\",\"bar\":" << at << ",\"swing\":" << g.swing << ",\"why\":["; for (size_t i = 0; i < g.why.size(); ++i) js << (i ? "," : "") << "\"" << g.why[i] << "\""; js << "]}";
    }
    std::stable_sort (both.notes.begin(), both.notes.end(), [] (auto& a, auto& b) { return a.start < b.start; });
    js << "],\"notes\":["; for (size_t i = 0; i < both.notes.size(); ++i) { const auto& n = both.notes[i]; js << (i ? "," : "") << "[" << onTick (n, 0) << "," << offTick (n, 0) << "," << n.semi << "," << std::lround (n.velocity * 127) << "," << n.layer << "," << n.ghost << "]"; } js << "]}\n";
    const auto save = [&] (const std::string& name, const std::vector<uint8_t>& m) { std::ofstream (dir + "/" + name, std::ios::binary).write ((const char*) m.data(), (std::streamsize) m.size()); };
    for (int layer : { 0, 1 })
    {
        Pattern one; one.bars = totalBars; for (auto& n : both.notes) if (n.layer == layer) one.notes.push_back (n);
        // the root must not depend on the layer: the accents alone would be placed from another lowest note
        const int root = rootFor (-5, key); const int shift = root - rootFor (lowestSemi (one), key); for (auto& n : one.notes) n.semi += shift;
        save (layer == 0 ? "Grundbass.mid" : "Akzente.mid", midiFile (one, key, bpm, 0));
    }
    for (size_t k = 0; k < patches().size(); ++k) for (int layer : { 0, 1 })
    {
        Params f = patches()[k].foundation, a = patches()[k].accent; f.pump = a.pump = 0; if (layer == 1) f.trimDb = -200;      // the bench ducks every sound the same way
        Engine e; e.prepare (sr); e.loops.publish (both); const int n = (int) std::lround (totalBars * 240 / bpm * sr), block = 256; std::vector<float> l ((size_t) (n + block)), r (l.size()), out;
        for (int pos = 0; pos < n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], block, f, { pos * bpm / 60 / sr, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, key, 0, layer == 0 ? nullptr : &a);
        for (int i = 0; i < n; ++i) { out.push_back (l[(size_t) i]); out.push_back (r[(size_t) i]); }
        std::ofstream (dir + "/S" + std::to_string (k + 1) + (layer == 0 ? "__Grundbass.raw" : "__Akzente.raw"), std::ios::binary).write ((const char*) out.data(), (std::streamsize) (out.size() * 4));
    }
}
