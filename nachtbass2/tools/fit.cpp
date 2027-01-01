// Fits the engine to one reference note in C (a yardstick for the engine, never product content).
// fit <mono float raw, 48 kHz> <output raw> <voices 1|2> <evaluations> <seed>   or   fit <raw> <raw>
// Distance: mean absolute dB difference over 27 third octave bands and about 30 points in time, loud parts count more.
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include "Engine.h"
using namespace nb2;
static constexpr int sr = 48000;
struct Range { const char* name; float lo, hi; bool lg; };
static const Range R[] = { { "sub", 0, 1, 0 }, { "biss", 0, 1, 0 }, { "drive", 0, 1, 0 }, { "reso", 0, .9f, 0 }, { "fBase", 40, 4000, 1 }, { "fEnv", -1, 1, 0 }, { "fDecay", .01f, 1, 1 }, { "aDecay", .03f, 2, 1 }, { "aSustain", 0, 1, 0 },
    { "aRelease", .005f, .3f, 1 }, { "wave", 0, 1, 0 }, { "detune", 0, .3f, 0 }, { "punch", 0, 1, 0 }, { "subWarm", 0, 1, 0 }, { "farbe", 0, 1, 0 }, { "pitchEnv", -12, 24, 0 }, { "pitchDecay", .004f, .25f, 1 }, { "bissHp", 20, 400, 1 }, { "length", .05f, .7f, 1 },
    { "octave", -.49f, 2.49f, 0 }, { "subOct", -.49f, 1.49f, 0 }, { "voice", -24, 12, 0 } };
static constexpr int N = (int) std::size (R);
struct Gene { int model = 0, filter = 0; std::array<float, N> x {}; };
using Sound = std::vector<Gene>;
static float val (const Gene& g, int i) { const auto& r = R[i]; const float u = std::clamp (g.x[(size_t) i], 0.f, 1.f); return r.lg ? r.lo * std::pow (r.hi / r.lo, u) : r.lo + (r.hi - r.lo) * u; }
static std::vector<float> render (const Sound& s, int n)
{
    std::vector<float> out ((size_t) n);
    for (size_t v = 0; v < s.size(); ++v)
    {
        const auto& g = s[v]; Params p; int i = 0; for (float* q : { &p.sub, &p.biss, &p.drive, &p.reso, &p.fBase, &p.fEnv, &p.fDecay, &p.aDecay, &p.aSustain, &p.aRelease, &p.wave, &p.detune, &p.punch, &p.subWarm, &p.farbe, &p.pitchEnv, &p.pitchDecay, &p.bissHp }) *q = val (g, i++);
        const double len = val (g, 18); p.catchOct = (int) std::lround (val (g, 19)); p.subOct = (int) std::lround (val (g, 20)); p.model = g.model; p.filterType = g.filter; p.pump = p.chorus = p.drift = 0;
        Pattern pat; pat.bars = 2; Note note; note.start = 0; note.length = (int) std::lround (len * 2 * stepTicks * 4); note.semi = 0; note.velocity = 1; pat.notes.push_back (note);      // 120 BPM
        Engine e; e.prepare (sr); e.loops.publish (pat); std::array<float, 256> l, r; const float gain = v ? std::pow (10.f, val (g, 21) / 20) : 1;
        for (int pos = 0; pos < n; pos += 256) { e.process (l.data(), r.data(), 256, p, { pos * 2.0 / sr, 120, true }, nullptr, 0, Mode::Pattern, Start::Transport, 0, 0); for (int k = 0; k < 256 && pos + k < n; ++k) out[(size_t) (pos + k)] += gain * (l[(size_t) k] + r[(size_t) k]) / 2; }
    }
    return out;
}
static void fft (std::vector<std::complex<float>>& a)
{
    const size_t n = a.size(); static std::vector<std::complex<float>> w; if (w.size() != n / 2) { w.resize (n / 2); for (size_t i = 0; i < n / 2; ++i) w[i] = std::polar (1.f, (float) (-2 * M_PI * i / n)); }
    for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { auto u = a[i + k], t = a[i + k + len / 2] * w[k * (n / len)]; a[i + k] = u + t; a[i + k + len / 2] = u - t; }
}
static constexpr int bands = 27, size = 4096;
static size_t onset (const std::vector<float>& x) { float m = 0; for (float v : x) m = std::max (m, std::abs (v)); size_t i = 0; while (i < x.size() && std::abs (x[i]) < m * .03f) ++i; return i; }
/** Two windows: long (85 ms) for the low bands, short (21 ms) for everything above 400 Hz, where the attack sits. */
static std::vector<float> picture (const std::vector<float>& x)
{
    std::vector<float> out; const long a = (long) onset (x);
    for (int f = 0; f < 30; ++f)
    {
        const long mid = a + (f < 15 ? 200 + f * 480 : 7400 + (f - 15) * 1200); std::array<float, bands> e {};
        for (int pass = 0; pass < 2; ++pass)
        {
            const int w = pass ? 1024 : 4096; std::vector<std::complex<float>> b (size);
            for (int i = 0; i < w; ++i) { const long k = mid - w / 2 + i; if (k >= 0 && k < (long) x.size()) b[(size_t) i] = x[(size_t) k] * (.5f - .5f * std::cos (2 * (float) M_PI * i / w)) / (float) w; }
            fft (b); for (int i = 2; i < size / 2; ++i) { const float hz = (float) i * sr / size; const int n = (int) std::floor (3 * std::log2 (hz / 27.5f)); if (n >= 0 && n < bands && (hz > 400) == (pass == 1)) e[(size_t) n] += std::norm (b[(size_t) i]) * (pass ? 4 : 1); }
        }
        for (float v : e) out.push_back (10 * std::log10 (v + 1e-14f));
    }
    return out;
}
static float distance (const std::vector<float>& t, const std::vector<float>& y, float* gain = nullptr)
{
    float top = -200; for (float v : t) top = std::max (top, v); const float floor = top - 50; double wd = 0, w = 0;      // gain: weighted mean difference where both are audible
    for (size_t i = 0; i < t.size(); ++i) if (t[i] > top - 30) { const double k = std::pow (10., (t[i] - top) / 30); wd += k * (t[i] - std::max (y[i], t[i] - 40)); w += k; }
    const float g = (float) (wd / w); if (gain) *gain = g; double s = 0, q = 0;
    for (size_t i = 0; i < t.size(); ++i) { const float a = std::max (t[i], floor), b = std::max (y[i] + g, floor); const double k = .15 + (std::max (a, b) - floor) / 50; s += k * std::abs (a - b); q += k; }
    return (float) (s / q);
}
int main (int argc, char** argv)
{
    auto read = [] (const char* path) { std::vector<float> x; FILE* f = fopen (path, "rb"); float v; while (f && fread (&v, 4, 1, f) == 1) x.push_back (v); if (f) fclose (f); return x; };
    if (argc == 3) { printf ("%.2f\n", distance (picture (read (argv[1])), picture (read (argv[2])))); return 0; }      // only compare two files
    if (argc != 6) return 1;
    const auto x = read (argv[1]); const int n = (int) x.size(), voices = atoi (argv[3]), budget = atoi (argv[4]); if (n < 4800) return 1;
    const auto target = picture (x); std::mt19937 rng ((unsigned) atoi (argv[5])); std::uniform_real_distribution<float> u (0, 1); std::normal_distribution<float> gauss;
    auto score = [&] (const Sound& s) { const auto y = render (s, n); for (float v : y) if (! std::isfinite (v)) return 99.f; return distance (target, picture (y)); };
    struct Entry { Sound s; float d; }; auto randomGene = [&] { Gene g; g.model = (int) (u (rng) * 7); g.filter = (int) (u (rng) * 6); for (auto& v : g.x) v = u (rng); return g; };
    // differential evolution in islands: one per model for the first voice, then the best islands go on
    std::vector<std::vector<Entry>> islands; const int pop = 24;
    for (int m = 0; m < 7; ++m) { std::vector<Entry> p; for (int i = 0; i < pop; ++i) { Sound s; for (int v = 0; v < voices; ++v) s.push_back (randomGene()); s[0].model = m; if (voices > 1) s[1].x[0] = 0; const float d = score (s); p.push_back ({ s, d }); } islands.push_back (p); }
    int used = 7 * pop, stage = 0; auto best = [] (const std::vector<Entry>& p) { return *std::min_element (p.begin(), p.end(), [] (auto& a, auto& b) { return a.d < b.d; }); };
    while (used < budget)
    {
        for (auto& p : islands) for (int i = 0; i < pop; ++i)
        {
            const auto a = p[(size_t) (rng() % pop)].s, b = p[(size_t) (rng() % pop)].s, top = best (p).s; Sound c = p[(size_t) i].s; const float F = .4f + .5f * u (rng), cr = .3f + .6f * u (rng); const bool toBest = u (rng) < .5f, small = u (rng) < .25f;
            for (size_t v = 0; v < c.size(); ++v)
            {
                for (size_t k = 0; k < N; ++k) { if (small) { c[v].x[k] = top[v].x[k] + (u (rng) < .2f ? .08f * gauss (rng) : 0); } else if (u (rng) < cr) c[v].x[k] += (toBest ? F * (top[v].x[k] - c[v].x[k]) : 0) + F * (a[v].x[k] - b[v].x[k]); if (c[v].x[k] < 0 || c[v].x[k] > 1) c[v].x[k] = u (rng) < .5f ? std::clamp (c[v].x[k], 0.f, 1.f) : u (rng); }
                if (u (rng) < .2f) c[v].filter = a[v].filter;
                if (u (rng) < .03f) c[v].filter = (int) (rng() % 6);
                if (v && u (rng) < .05f) c[v].model = (int) (rng() % 7);
            }
            const float d = score (c); ++used; if (d <= p[(size_t) i].d) p[(size_t) i] = { c, d };
        }
        if ((stage == 0 && used > budget / 3) || (stage == 1 && used > budget * 2 / 3)) { std::sort (islands.begin(), islands.end(), [&] (auto& a, auto& b) { return best (a).d < best (b).d; }); if (stage == 0) for (auto& p : islands) fprintf (stderr, "  model %d: %.2f\n", best (p).s[0].model, best (p).d); islands.resize (stage ? 1 : 3); ++stage; }
    }
    const auto e = best (islands[0]); auto y = render (e.s, n); float g; distance (target, picture (y), &g); g = std::pow (10.f, g / 20); const long shift = (long) onset (y) - (long) onset (x);
    FILE* f = fopen (argv[2], "wb"); for (long i = 0; i < n; ++i) { const float v = i + shift >= 0 && i + shift < n ? g * y[(size_t) (i + shift)] : 0; fwrite (&v, 4, 1, f); } fclose (f);
    printf ("distance %.2f dB\n", e.d); for (auto& s : e.s) { printf ("voice model %d filter %d", s.model, s.filter); for (int i = 0; i < N; ++i) printf (" %s %.3g", R[i].name, val (s, i)); puts (""); }
}
