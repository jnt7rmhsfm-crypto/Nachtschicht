// CPU benchmark for NACHTBASS: share of one core per preset (real-time = 100 %).
// Usage: bench [sampleRate] [blockSize]
#include <chrono>
#include <cstdio>
#include <xmmintrin.h>
#include "BassPresets.h"

int main (int argc, char** argv)
{
    _mm_setcsr (_mm_getcsr() | 0x8040);      // flush denormals, like the plugin does
    const int sr = argc > 1 ? atoi (argv[1]) : 44100, block = argc > 2 ? atoi (argv[2]) : 256;
    const double bpm = 128.0; double sum = 0, worst = 0; const char* worstName = "";
    std::vector<float> L ((size_t) block), R ((size_t) block);
    std::vector<nb::MidiEvent> none;
    auto run = [&] (const nb::Preset& ps, bool playing)
    {
        nb::Engine e; e.prepare (sr);
        const auto pat = nb::patternFromLine (nb::bassLines()[(size_t) ps.line]);
        e.setPattern (&pat);
        const int total = sr * 15;
        const auto t0 = std::chrono::steady_clock::now();
        for (int pos = 0; pos < total; pos += block)
        {
            nb::Transport tr; tr.bpm = bpm; tr.ppq = pos * bpm / 60.0 / sr; tr.running = playing;
            e.process (L.data(), R.data(), block, ps.p, tr, none, nb::Mode::Pattern, nb::Start::Transport, 9, 0, false);
        }
        return std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 15.0 * 100.0;
    };
    for (const auto& ps : nb::presets())
    {
        const double c = run (ps, true);
        printf ("%-22s %5.2f %%\n", ps.name, c);
        sum += c; if (c > worst) { worst = c; worstName = ps.name; }
    }
    printf ("average %.2f %%   worst %.2f %% (%s)   stopped %.2f %%\n", sum / (double) nb::presets().size(), worst, worstName, run (nb::presets()[0], false));
}
