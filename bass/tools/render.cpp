// Offline renderer for NACHTBASS: renders every preset with its line (8 bars), measures loudness
// and clicks. Usage: render <outdir> [bpm] [--drums] [--trim]
#include <cstdio>
#include <cstring>
#include <string>
#include "BassPresets.h"

static void writeWav (const std::string& path, const std::vector<float>& l, const std::vector<float>& r, int sr)
{
    FILE* f = fopen (path.c_str(), "wb");
    const int n = (int) l.size(), bytes = n * 4;
    auto w32 = [&] (int v) { fwrite (&v, 4, 1, f); }; auto w16 = [&] (short v) { fwrite (&v, 2, 1, f); };
    fwrite ("RIFF", 1, 4, f); w32 (36 + bytes); fwrite ("WAVEfmt ", 1, 8, f); w32 (16); w16 (1); w16 (2); w32 (sr); w32 (sr * 4); w16 (4); w16 (16);
    fwrite ("data", 1, 4, f); w32 (bytes);
    for (int i = 0; i < n; ++i) { short a = (short) std::clamp (l[i] * 32767.0f, -32767.0f, 32767.0f), b = (short) std::clamp (r[i] * 32767.0f, -32767.0f, 32767.0f); w16 (a); w16 (b); }
    fclose (f);
}

int main (int argc, char** argv)
{
    const std::string out = argc > 1 ? argv[1] : ".";
    const double bpm = argc > 2 ? atof (argv[2]) : 125.0;
    bool drums = false, trimOnly = false; float cutoff = 0.5f; bool sweep = false; bool subOnly = false;
    for (int i = 3; i < argc; ++i) { if (! strcmp (argv[i], "--drums")) drums = true; if (! strcmp (argv[i], "--trim")) trimOnly = true; if (! strcmp (argv[i], "--sweep")) sweep = true; if (! strcmp (argv[i], "--subonly")) subOnly = true; }
    const int sr = 44100, block = 256;
    const auto& ps = nb::presets();
    const auto& lines = nb::bassLines();
    for (auto& l : lines) if (! ((strlen (l.a) == 32 && strlen (l.b) == 32) || (strlen (l.a) == 64 && strlen (l.b) == 64))) { printf ("BAD LINE %s %zu %zu\n", l.name, strlen (l.a), strlen (l.b)); return 1; }

    if (argc > 3 && ! strcmp (argv[3], "--dumplines"))
    {
        printf ("[");
        for (size_t li = 0; li < lines.size(); ++li)
        {
            const auto pat = nb::patternFromLine (lines[li]);
            printf ("%s{\"name\": \"%s\", \"cat\": \"%s\", \"rootLow\": %d, \"lowest\": %d, \"notes\": [", li ? ", " : "", lines[li].name, lines[li].category, lines[li].rootLow, lines[li].lowest);
            for (size_t k = 0; k < pat.notes.size(); ++k)
            {
                const auto& n = pat.notes[k];
                printf ("%s[%d, %d, %d, %.2f, %d]", k ? ", " : "", n.step, n.length, n.semi, n.velocity, n.slide ? 1 : 0);
            }
            printf ("]}");
        }
        printf ("]\n");
        return 0;
    }
    printf ("{");
    for (size_t pi = 0; pi < ps.size(); ++pi)
    {
        nb::Engine e; e.prepare (sr);
        const auto pat = nb::patternFromLine (lines[(size_t) ps[pi].line]);
        e.setPattern (&pat);
        nb::Params p = ps[pi].p;
        if (trimOnly) p.trimDb = 0;
        if (subOnly) { p.biss = 0; p.pump = 0; p.punch = 0; p.subWarm = 0; }
        const int bars = sweep ? 16 : 8;
        const int total = (int) (bars * 4 * 60.0 / bpm * sr) + sr / 2;
        std::vector<float> L (total), R (total);
        nb::Transport tr; tr.bpm = bpm;
        std::vector<nb::MidiEvent> none;
        double maxStep = 0; double sum = 0;
        for (int pos = 0; pos < total; pos += block)
        {
            const int n = std::min (block, total - pos);
            tr.ppq = pos * bpm / 60.0 / sr;
            tr.running = pos < total - sr / 2;
            if (sweep) p.cutoff = 0.15f + 0.8f * (float) pos / total; else p.cutoff = cutoff;
            e.process (&L[(size_t) pos], &R[(size_t) pos], n, p, tr, none, nb::Mode::Pattern, nb::Start::Transport, getenv ("NB_KEY") ? atoi (getenv ("NB_KEY")) : 9, 0, false);
        }
        long cntActive = 0;
        for (int b0 = 0; b0 + 2048 <= total; b0 += 2048) { double e = 0; for (int i = b0; i < b0 + 2048; ++i) e += L[i] * L[i]; if (e / 2048 > 1e-5) { sum += e; cntActive += 2048; } }
        for (int i = 1; i < total; ++i) { if (i > 1) maxStep = std::max (maxStep, (double) std::abs (L[i] - 2 * L[i - 1] + L[i - 2])); }
        const double rms = 10 * std::log10 (sum / std::max (1L, cntActive) + 1e-12);
        double pk = 0; for (int i = 0; i < total; ++i) pk = std::max (pk, (double) std::abs (L[i]));
        printf ("%s\"%s\": [%.2f, %.3f, %.2f]", pi ? ", " : "", ps[pi].name, rms, maxStep, 20 * std::log10 (pk + 1e-9));
        if (drums)
        {
            const double spb = 60.0 / bpm * sr;
            for (int i = 0; i < total; ++i)
            {
                const double beat = i / spb; const double ph = beat - std::floor (beat);
                const double t = ph * 60.0 / bpm;  // seconds since beat
                float k = (float) (std::sin (2 * M_PI * (50 * t + 90 * 0.03 * (1 - std::exp (-t / 0.03)))) * std::exp (-t / 0.22) * 0.75);
                const double ph8 = std::fmod (beat + 0.5, 1.0); const double th = ph8 * 60.0 / bpm;
                static uint32_t s = 1; s = s * 1664525u + 1013904223u; const float nz = ((s >> 9) / 4194304.0f - 1.0f);
                static float hpz = 0; float hh = nz - hpz; hpz = nz * 0.3f + hpz * 0.7f;
                hh *= (float) std::exp (-th / 0.03) * 0.12f;
                if (i < total - sr / 2) { L[i] += k + hh; R[i] += k + hh * 0.9f; }
            }
        }
        if (! trimOnly)
        {
            std::string name = ps[pi].name; for (auto& c : name) if (c == ' ') c = '_';
            char buf[512]; snprintf (buf, sizeof buf, "%s/%02zu_%s.wav", out.c_str(), pi + 1, name.c_str());
            writeWav (buf, L, R, sr);
        }
    }
    printf ("}\n");
}
