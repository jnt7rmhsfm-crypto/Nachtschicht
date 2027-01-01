// Offline renderer. render sounds <dir>            every sound with the same notes (for the level match)
//                   render test <seed> <dir>       the blind test: 5 scenes per family, order shuffled, all from one seed
#include <cstdio>
#include <cstdlib>
#include <string>
#include "Engine.h"
#include "Generator.h"
#include "MidiFile.h"
using namespace nb2;

static constexpr int sr = 48000;
static constexpr double bpm = 128;

static void wav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r)
{
    FILE* f = fopen (path.c_str(), "wb"); const uint32_t bytes = (uint32_t) l.size() * 8;
    const auto w = [&] (uint32_t v, int n) { fwrite (&v, (size_t) n, 1, f); };
    fwrite ("RIFF", 1, 4, f); w (36 + bytes, 4); fwrite ("WAVEfmt ", 1, 8, f); w (16, 4); w (3, 2); w (2, 2); w (sr, 4); w (sr * 8, 4); w (8, 2); w (32, 2); fwrite ("data", 1, 4, f); w (bytes, 4);
    for (size_t i = 0; i < l.size(); ++i) { fwrite (&l[i], 4, 1, f); fwrite (&r[i], 4, 1, f); }
    fclose (f);
}

/** Two passes, the second one is kept: the loop sounds as it does in a running song. */
static void bass (const Pattern& p, const Params& prm, int key, const std::string& path)
{
    Engine e; e.prepare (sr); e.loops.publish (p);
    const double inc = bpm / 60 / sr; const int n = (int) std::lround (p.bars * 4 / inc), block = 256;
    std::vector<float> l ((size_t) (2 * n + block)), r (l.size());
    for (int pos = 0; pos < 2 * n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], block, prm, { pos * inc, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, key, 0);
    wav (path, { l.begin() + n, l.begin() + 2 * n }, { r.begin() + n, r.begin() + 2 * n });
}

static std::string quoted (const std::string& s) { return "\"" + s + "\""; }

int main (int argc, char** argv)
{
    if (argc == 3 && std::string (argv[1]) == "sounds")
    {
        Pattern p; p.bars = 2;
        for (int s : { 2, 6, 9, 10, 15, 18, 22, 27, 30 }) { Note n; n.start = s * stepTicks; n.length = stepTicks * (s % 2 ? 1 : 2); n.velocity = s % 2 ? 0.7f : 0.95f; p.notes.push_back (n); }
        for (size_t i = 0; i < sounds().size(); ++i) { auto q = sounds()[i].p; q.trimDb = 0; bass (p, q, 7, std::string (argv[2]) + "/" + std::to_string (i) + ".wav"); }
        return 0;
    }
    if (argc != 4 || std::string (argv[1]) != "test") { printf ("usage: render sounds <dir> | render test <seed> <dir>\n"); return 1; }
    const uint64_t seed = std::strtoull (argv[2], nullptr, 16); const std::string dir = argv[3];
    Random r (seed);
    std::vector<Scene> made;
    for (int round = 0; round < 5; ++round) for (int f = 0; f < numFamilies; ++f) made.push_back (Generator::next (r.next(), made, f));
    std::vector<int> order; for (int i = 0; i < (int) made.size(); ++i) order.push_back (i);
    for (int i = (int) order.size() - 1; i > 0; --i) std::swap (order[(size_t) i], order[(size_t) r.below (i + 1)]);
    printf ("[");
    for (size_t i = 0; i < order.size(); ++i)
    {
        const auto& s = made[(size_t) order[i]];
        const int key = std::array<int, 6> { 4, 5, 6, 7, 9, 10 }[(size_t) r.below (6)];       // E F F# G A A#
        const std::string no = (i < 9 ? "0" : "") + std::to_string (i + 1);
        const auto p = arrange (s);
        bass (p, sounds()[(size_t) s.sound].p, key, dir + "/bass_" + no + ".wav");
        const auto m = midiFile (p, key, bpm); FILE* f = fopen ((dir + "/" + no + ".mid").c_str(), "wb"); fwrite (m.data(), 1, m.size(), f); fclose (f);
        printf ("%s{\"nr\":\"%s\",\"family\":%s,\"seed\":\"%016llx\",\"sound\":%s,\"key\":%d,\"form\":%s,\"why\":[", i ? ",\n" : "", no.c_str(), quoted (familyNames[s.family]).c_str(), (unsigned long long) s.seed, quoted (sounds()[(size_t) s.sound].name).c_str(), key, quoted (s.form).c_str());
        for (size_t k = 0; k < s.why.size(); ++k) printf ("%s%s", k ? "," : "", quoted (s.why[k]).c_str());
        printf ("]}");
    }
    printf ("]\n");
}
