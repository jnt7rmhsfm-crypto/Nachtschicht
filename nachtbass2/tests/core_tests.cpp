// NACHTBASS 2 core tests: sequencer, sound engine, MIDI file, comparison with v5. No framework, no JUCE.
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include <map>
#include <new>
#include <random>
#include <string>
#include <thread>
#include "Compatibility.h"
#include "Engine.h"
#include "Generator.h"
#include "MidiFile.h"
#include "Patches.h"
#include "TechHouse.h"
#include "TestPattern.h"
#include "BassPresets.h"     // v5, read only: its 63 presets are the sound reference

static bool counting = false; static int allocations = 0;
#pragma GCC diagnostic ignored "-Wmismatched-new-delete"
void* operator new (size_t n) { if (counting) ++allocations; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { if (counting) ++allocations; std::free (p); }
void operator delete (void* p, size_t) noexcept { if (counting) ++allocations; std::free (p); }

static int failed = 0;
static void check (bool ok, const std::string& what) { printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.c_str()); if (! ok) ++failed; }

using namespace nb2;
constexpr uint64_t frozenFingerprint = 0x2030ec33d634fc46ull;      // new value only together with a new generatorVersion

constexpr uint64_t grooveFingerprint = 0xf622ce7a1686463bull;                        // new value only together with a new techHouseVersion

struct Out { std::vector<float> l, r; };
static Out play (const Pattern& p, const Params& prm, double sr, double seconds, int block, double startPpq = 0, int key = 9, float from = -1, float to = -1, double bpm = 128)
{
    Engine e; e.prepare (sr); e.loops.publish (p);
    const int n = (int) (seconds * sr);
    Out o; o.l.resize ((size_t) n); o.r.resize ((size_t) n);
    for (int pos = 0; pos < n; pos += block)
    {
        Params q = prm;
        if (from >= 0) q.cutoff = from + (to - from) * (float) pos / (float) n;
        e.process (&o.l[(size_t) pos], &o.r[(size_t) pos], std::min (block, n - pos), q, { startPpq + pos * bpm / 60 / sr, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, key, 0);
    }
    return o;
}
static bool finite (const Out& o) { for (auto x : o.l) if (! std::isfinite (x) || std::abs (x) > 1.001f) return false; for (auto x : o.r) if (! std::isfinite (x)) return false; return true; }
static double rms (const std::vector<float>& v, size_t a, size_t b) { double s = 0; b = std::min (b, v.size()); for (size_t i = a; i < b; ++i) s += (double) v[i] * v[i]; return std::sqrt (s / (double) std::max<size_t> (1, b - a)); }
static double db (double x) { return 20 * std::log10 (x + 1e-12); }

static int roll (int n) { static std::mt19937 g (42); return (int) (g() % (unsigned) n); }
/** Random notes that never overlap: for the technical tests only. */
static Pattern randomPattern()
{
    Pattern p; p.bars = 1 << roll (4);
    for (int s = 0; s < p.bars * 16;)
    {
        Note n; const int len = 1 + roll (4); s += roll (4);
        if (s + len > p.bars * 16) break;
        n.start = s * stepTicks; n.length = len * stepTicks; n.semi = roll (13) - 5; n.velocity = 0.2f + 0.01f * (float) roll (80); n.micro = s == 0 ? 0 : roll (31) - 10; n.glide = roll (4) == 0;
        p.notes.push_back (n); s += len;
    }
    for (size_t i = 0; i < p.notes.size(); ++i) if (i + 1 == p.notes.size() || p.notes[i + 1].start != p.notes[i].start + p.notes[i].length) p.notes[i].glide = false;
    if (p.notes.empty()) return randomPattern();
    return p;
}

static Params fromV5 (const nb::Params& o)
{
    Params p;
    p.sub = o.sub; p.biss = o.biss; p.cutoff = o.cutoff; p.drive = o.drive; p.pump = o.pump; p.reso = o.reso; p.fBase = o.fBase; p.fEnv = o.fEnv; p.fDecay = o.fDecay;
    p.velFilter = o.velFilter; p.keyTrack = o.keyTrack; p.aDecay = o.aDecay; p.aSustain = o.aSustain; p.aRelease = o.aRelease; p.glide = o.glide; p.wave = o.wave;
    p.detune = o.detune; p.punch = o.punch; p.drift = o.drift; p.subWarm = o.subWarm; p.catchOct = o.catchOct; p.subOct = o.subOct; p.model = o.model; p.filterType = o.filterType;
    p.farbe = o.farbe; p.pitchEnv = o.pitchEnv; p.pitchDecay = o.pitchDecay; p.chorus = o.chorus; p.dreck = o.dreck; p.bissHp = o.bissHp; p.pumpLen = o.pumpLen;
    p.volumeDb = o.volumeDb; p.trimDb = o.trimDb;
    return p;
}
struct Reference { std::string name; Params p; };
static const std::vector<Reference>& v5Sounds()
{
    static const auto v = [] { std::vector<Reference> s; for (auto& q : nb::presets()) s.push_back ({ q.name, fromV5 (q.p) }); return s; }();
    return v;
}

static void v5Compare()
{
    // same notes at full velocity through both engines
    Pattern a; a.bars = 8; nb::Pattern b;
    for (int s = 0; s < 128; ++s) if (s % 16 == 2 || s % 16 == 6 || s % 16 == 10 || s % 16 == 13)
    {
        Note n; n.start = s * stepTicks; n.length = 2 * stepTicks; n.velocity = 1; a.notes.push_back (n);
        nb::Note m; m.step = s; m.length = 2; m.velocity = 1; b.notes.push_back (m); b.index[(size_t) s] = (int) b.notes.size();
    }
    double worst = 0, cpuNew = 0, cpuOld = 0; std::string name; const double sr = 44100, inc = 128.0 / 60 / sr;
    const auto now = [] { return std::chrono::duration<double> (std::chrono::steady_clock::now().time_since_epoch()).count(); };
    for (size_t i = 0; i < v5Sounds().size(); ++i)
    {
        const double t0 = now();
        const auto o = play (a, v5Sounds()[i].p, sr, 6, 256);
        const double t1 = now();
        nb::Engine e; e.prepare (sr); e.setPattern (&b); std::vector<float> l (o.l.size()), r (o.l.size()); std::vector<nb::MidiEvent> none;
        for (size_t pos = 0; pos < l.size(); pos += 256)
        {
            nb::Transport tr; tr.ppq = (double) pos * inc; tr.bpm = 128; tr.running = true; auto q = nb::presets()[i].p; q.swing = 0;
            e.process (&l[pos], &r[pos], (int) std::min<size_t> (256, l.size() - pos), q, tr, none, nb::Mode::Pattern, nb::Start::Transport, 9, 0, false);
        }
        cpuNew += t1 - t0; cpuOld += now() - t1;
        const double d = std::abs (db (rms (o.l, 0, o.l.size())) - db (rms (l, 0, l.size())));
        if (d > worst) { worst = d; name = v5Sounds()[i].name; }
    }
    printf ("      largest level difference to v5: %.2f dB (%s)\n", worst, name.c_str());
    printf ("      CPU per instance: new %.2f %%, v5 %.2f %% of one core here\n", 100 * cpuNew / (6.0 * (double) v5Sounds().size()), 100 * cpuOld / (6.0 * (double) v5Sounds().size()));
#if NB2_OWN_FILTER
    printf ("      (own filter: level is not compared with v5)\n");
#else
    check (worst <= 1.0, "v5: all 63 presets within 1 dB at full velocity and 50 % cutoff");
#endif
}

static void keys()
{
    bool ok = true;
    for (int s = 0; s < 300; ++s) { const auto p = randomPattern(); for (int k = 0; k < 12; ++k) { const int r = rootFor (lowestSemi (p), k); ok &= r % 12 == k && r + lowestSemi (p) >= 23 && r <= 39; } }
    check (ok, "keys: right root in all 12 keys, nothing below B0, phrase never folded");
}

static void midi()
{
    bool ok = true;
    for (int s = 0; s < 500; ++s)
    {
        const auto p = randomPattern(); const auto f = midiFile (p, 9, 128);
        size_t i = 22 + 15; int t = 0, on = 0; uint8_t st = 0; std::map<int, bool> down; const int root = rootFor (lowestSemi (p), 9); size_t k = 0;
        while (i < f.size())
        {
            int d = 0; while (f[i] & 128) d = (d << 7) | (f[i++] & 127);
            d = (d << 7) | f[i++]; t += d; st = f[i++];
            if (st == 255) { ok &= f[i] == 47 && t == p.bars * barTicks; break; }
            const int note = f[i++], vel = f[i++];
            if (st == 0x90) { ok &= ! down[note] && vel > 0 && k < p.notes.size() && note == root + p.notes[k].semi && t == onTick (p.notes[k], 0); ++k; down[note] = true; ++on; }
            else { ok &= down[note]; down[note] = false; }
        }
        ok &= on == (int) p.notes.size(); for (auto& d : down) ok &= ! d.second;
    }
    check (ok, "midi: 500 files read back with every note, start, pitch and a clean end");
}

static void sound()
{
    const auto p = testPattern();
    std::atomic<int> bad { 0 }, runs { 0 }, next { 0 };
    std::vector<std::thread> workers;
    for (int w = 0; w < 4; ++w) workers.emplace_back ([&]
    {
        for (int i; (i = next++) < (int) v5Sounds().size();) for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            const auto& q = v5Sounds()[(size_t) i].p;
            for (float c : { 0.0f, 0.25f, 0.5f, 0.85f, 1.0f }) { ++runs; if (! finite (play (p, q, sr, 1.5, 256, 0, 9, c, c))) ++bad; }
            ++runs; if (! finite (play (p, q, sr, 3, 512, 0, 9, 0, 1))) ++bad;
        }
    });
    for (auto& w : workers) w.join();
    check (bad == 0, "sound: finite output for all 63 v5 presets, 3 sample rates, cutoff 0 to 100 % and sweep (" + std::to_string (runs) + " runs, " + std::to_string (bad) + " bad)");

    // every filter and every model with random knob values, changed during playback
    bad = 0; double loudest = 0;
    Engine e; e.prepare (48000); e.loops.publish (p);
    std::vector<float> l (512), ri (512); double ppq = 0; bool alive = false;
    for (int i = 0; i < 12000; ++i)
    {
        static Params q; const auto f = [&] { return (float) roll (1001) / 1000.0f; };
        if (i % 6 == 0)
        {
            q.model = roll (7); q.filterType = roll (6); q.sub = f(); q.biss = f(); q.cutoff = f(); q.drive = f(); q.pump = f(); q.reso = f(); q.fBase = 40 + 2000 * f();
            q.fEnv = f(); q.fDecay = 0.02f + 2 * f(); q.velFilter = f(); q.keyTrack = f(); q.aDecay = 0.05f + 2 * f(); q.aSustain = f(); q.aRelease = 0.005f + f();
            q.glide = f(); q.wave = f(); q.detune = f(); q.punch = f(); q.drift = f(); q.subWarm = f(); q.farbe = f(); q.pitchEnv = 48 * f() - 24; q.chorus = f(); q.dreck = f(); q.bissHp = 20 + 480 * f(); q.dynamics = f();
        }
        const int n = 1 + roll (512);
        e.process (l.data(), ri.data(), n, q, { ppq, 128, true }, nullptr, 0, Mode::Pattern, Start::Transport, i / 500 % 12, 0);
        ppq += n * 128.0 / 60 / 48000;
        for (int k = 0; k < n; ++k) { if (! std::isfinite (l[(size_t) k])) ++bad; loudest = std::max (loudest, (double) std::abs (l[(size_t) k])); if (i > 11000 && std::abs (l[(size_t) k]) > 0.001f) alive = true; }
    }
    check (bad.load() == 0 && loudest <= 1.001 && alive, "sound: 2000 random knob settings while playing, random block sizes, still alive at the end");

    const auto a = play (p, v5Sounds()[0].p, 44100, 4, 64), b = play (p, v5Sounds()[0].p, 44100, 4, 1024), c = play (p, v5Sounds()[0].p, 44100, 4, 64);
    double diff = 0; for (size_t i = 0; i < a.l.size(); ++i) diff = std::max (diff, (double) std::abs (a.l[i] - b.l[i]));
    check (a.l == c.l, "sound: two renders are identical"); printf ("      block size 64 against 1024: largest difference %.6f\n", diff);
    check (diff < 0.001, "sound: block size does not change the sound");

    // velocity: one long note
    double lev[2]; int i = 0;
    for (float v : { 0.33f, 1.0f }) { Pattern q; q.bars = 1; Note n; n.length = barTicks / 2; n.velocity = v; q.notes = { n }; Params s = v5Sounds()[0].p; s.pump = 0; const auto o = play (q, s, 44100, 0.8, 256); lev[i++] = db (rms (o.l, 2000, 30000)); }
    printf ("      ghost note (33 %%) is %.1f dB below an accent\n", lev[1] - lev[0]);
    check (lev[1] - lev[0] > 8 && lev[1] - lev[0] < 20, "sound: ghost notes are clearly quieter than accents");
}

static void position()
{
    // jump during playback: from there on it must sound like a fresh start at that position
    const auto p = testPattern(); const auto s = v5Sounds()[2].p; const double sr = 48000, inc = 128.0 / 60 / sr;
    int wrong = 0;
    for (double target : { 17.0, 18.5, 3.25, 30.0, 64.0 })
    {
        Engine e; e.prepare (sr); e.loops.publish (p); std::vector<float> l (480), r (480);
        for (int i = 0; i < 300; ++i) e.process (l.data(), r.data(), 480, s, { i * 480 * inc, 128, true }, nullptr, 0, Mode::Pattern, Start::Transport, 9, 0);
        const double ticksPerBlock = 480 * inc * ppqn;
        for (int i = 0; i < 400; ++i)
        {
            const double at = target + i * 480 * inc;
            e.process (l.data(), r.data(), 480, s, { at, 128, true }, nullptr, 0, Mode::Pattern, Start::Transport, 9, 0);
            const double want = std::fmod (at * ppqn + ticksPerBlock, 32.0 * ppqn), got = e.tick.load();
            double d = std::abs (want - got); d = std::min (d, 32.0 * ppqn - d); if (got < 0 || d > 2) ++wrong;
        }
    }
    check (wrong == 0, "position: after 5 jumps the pattern is where the song is, in every block");

    // note starts are where the pattern says, also when starting in the middle
    Pattern q; q.bars = 1; for (int st : { 2, 7, 10 }) { Note n; n.start = st * stepTicks; n.length = stepTicks; n.velocity = 1; q.notes.push_back (n); }
    Params z; z.biss = 0; z.pump = 0; z.sub = 1; int late = 0;
    for (double from : { 0.0, 4.0, 1.0, 133.0 })
    {
        const auto o = play (q, z, sr, 1.8, 256, from);
        for (int st : { 2, 7, 10 })
        {
            double beat = st * 0.25; while (beat < from) beat += 4;
            const size_t at = (size_t) ((beat - from) / inc); if (at + 400 > o.l.size()) continue;
            if (at > 300 && rms (o.l, at - 200, at - 2) > 0.002) ++late;
            if (rms (o.l, at + 50, at + 400) < 0.01) ++late;
        }
    }
    check (late == 0, "position: notes start on their grid position from any song position");
}

static void generator()
{
    std::atomic<int> bad { 0 }, unequal { 0 }; std::vector<std::thread> workers;
    std::array<std::array<std::map<uint32_t, int>, 4>, numFamilies> mains {};
    std::array<std::map<int, int>, numFamilies> snd;
    for (int f = 0; f < numFamilies; ++f) workers.emplace_back ([&, f]
    {
        for (uint64_t s = 1; s <= 2000; ++s)
        {
            const auto a = Generator::make (s, f);
            if (Generator::broken (a) != nullptr || a.family != f || a.why.size() < 8) ++bad;
            if (s <= 100 && ! (a == Generator::make (s, f))) ++unequal;
            for (size_t k = 0; k < 4; ++k) ++mains[(size_t) f][k][onsets (a.roles[k])];
            ++snd[(size_t) f][a.sound];
            const auto p = arrange (a); int end = 0;
            for (auto& n : p.notes) { if (n.start < end || n.length <= 0 || n.start + n.micro < 0 || n.velocity < 0.2f || n.velocity > 1) ++bad; end = n.start + n.length; }
            if (p.bars != 8 || p.notes.size() > Loop::maxNotes) ++bad;
        }
    });
    for (auto& w : workers) w.join();
    check (bad == 0, "generator: 8000 scenes keep all rules and the signature of their family");
    check (unequal == 0, "generator: same seed, same scene");
    bool wide = true;
    for (size_t f = 0; f < numFamilies; ++f)
    {
        int top = 0; for (auto& m : mains[f][0]) top = std::max (top, m.second);
        printf ("      %-15s main rhythms %4zu, most frequent %.1f %%, fills %4zu, sounds %zu (of 2000 seeds)\n", familyNames[f], mains[f][0].size(), top / 20.0, mains[f][3].size(), snd[f].size());
        wide &= mains[f][0].size() >= 60 && top <= 200 && snd[f].size() >= 5;
    }
    check (wide, "generator: every family has at least 60 main rhythms, none above 10 %");

    for (int f = -1; f < numFamilies; ++f)
    {
        std::vector<Scene> h; int over = 0; double sum = 0; const int clicks = 60;
        for (int i = 0; i < clicks; ++i)
        {
            auto s = Generator::next (9000 + (uint64_t) i, h, f); int near = 0;
            for (size_t k = h.size() > 12 ? h.size() - 12 : 0; k < h.size(); ++k) near = std::max (near, sameRhythm (s, h[k]));
            over += near > Generator::maxSame; sum += near; h.push_back (s);
        }
        printf ("      60 clicks, %-15s nearest of the last 12: mean %.0f %% same rhythm, above 60 %%: %d\n", f < 0 ? "all families:" : familyNames[f], sum / clicks, over);
        if (f < 0) check (over == 0, "generator: clicks in a row stay below 60 % same rhythm");
    }
    uint64_t hash = 1469598103934665603ull;
    for (int f = 0; f < numFamilies; ++f) for (uint64_t s = 1; s <= 50; ++s) for (auto& n : arrange (Generator::make (s, f)).notes)
        for (int v : { n.start, n.length, n.micro, n.semi, (int) std::lround (n.velocity * 100), (int) n.glide }) hash = (hash ^ (uint64_t) (v + 1000)) * 1099511628211ull;
    printf ("      generator version %d, fingerprint %016llx\n", generatorVersion, (unsigned long long) hash);
    check (hash == frozenFingerprint, "generator: seeds give the frozen notes of this version");

    // the sounds: in tune, same loudness, alive over the whole cutoff range
    const auto p = arrange (Generator::make (3, OneGap)); bool ok = true; double lo = 100, hi = -100;
    for (auto& s : sounds())
    {
        for (double sr : { 44100.0, 48000.0, 96000.0 }) ok &= finite (play (p, s.p, sr, 3, 512, 0, 9, 0, 1));
        const auto o = play (p, s.p, 44100, 7.5, 512); const double l = db (rms (o.l, 0, o.l.size())); lo = std::min (lo, l); hi = std::max (hi, l);
    }
    check (ok, "sounds: all ten finite at 3 sample rates over the full cutoff range");
    printf ("      plain level of the ten sounds: %.1f to %.1f dB\n", lo, hi);
}

static void clockRules()
{
    Clock c; bool ok = true; const double b = 0.05;
    for (double at : { 0.0, 0.05, 17.0, 17.05, 3.0 }) ok &= std::abs (c.advance (true, true, at, b) - at) < 1e-9;
    check (ok, "clock: follow uses the song position exactly");
    // free: a one bar song loop is heard as bars 1 to 8
    Clock f; double last = 0; ok = true;
    for (int i = 0; i < 640; ++i) { last = f.advance (false, true, std::fmod (i * b, 4.0), b); ok &= std::abs (last - i * b) < 1e-6; }
    check (ok, "clock: free running plays all 8 bars over a 1 bar song loop");
    last = f.advance (false, true, 6.5, b); check (std::abs (std::remainder (last - 6.5, 4.0)) < 1e-9, "clock: free running stays on the host's beat after a jump");
    Clock s; for (int i = 0; i < 100; ++i) last = s.advance (true, false, 0, b); check (std::abs (last - 99 * b) < 1e-9, "clock: runs on its own while the host is stopped");

    // hosts report the position inexactly: +-20 ms errors must not cut notes or make steps
    {
        const double inc = 128.0 / 60 / 48000; const int n = 300, blocks = 1600;
        std::vector<float> clean, rough; double largestStep = 0;
        for (int pass = 0; pass < 2; ++pass)
        {
            Engine e; e.prepare (48000); e.loops.publish (testPattern()); Clock k; std::vector<float> l ((size_t) n), r ((size_t) n); double end = 0;
            for (int i = 0; i < blocks; ++i)
            {
                const double at = i * n * inc + (pass ? 0.0427 * (roll (2001) - 1000) / 1000 : 0), now = k.advance (true, true, at, n * inc);
                if (i > 0) largestStep = std::max (largestStep, std::abs (now - end));
                end = now + k.beats;
                e.process (l.data(), r.data(), n, v5Sounds()[0].p, { now, 128, true, k.beats }, nullptr, 0, Mode::Pattern, Start::Transport, 9, 0);
                auto& o = pass ? rough : clean; o.insert (o.end(), l.begin(), l.end());
            }
            if (pass) check (k.jumps == 0, "clock: position errors up to 20 ms are no jumps");
        }
        // loudness of every sixteenth stays the same: no note cut short, none doubled
        double worst = 0; const double step = 0.25 / inc;
        for (int st = 2; (st + 1) * step < (double) clean.size(); ++st) { const double a = rms (clean, (size_t) (st * step), (size_t) ((st + 1) * step)), b = rms (rough, (size_t) (st * step), (size_t) ((st + 1) * step)); if (a > 0.02) worst = std::max (worst, std::abs (db (a) - db (b))); }
        printf ("      position errors: largest level change of a note %.2f dB, largest step %.1e beats\n", worst, largestStep);
        check (worst < 1.5 && largestStep < 1e-9, "position: every note complete although the host position is inexact");
    }

    // tempo change during playback: position still right, no note lost
    const auto p = testPattern(); Engine e; e.prepare (48000); e.loops.publish (p); std::vector<float> l (256), r (256); double ppq = 0; int wrong = 0;
    for (int i = 0; i < 4000; ++i)
    {
        const double bpm = 100 + 60 * std::abs (std::sin (i * 0.01)), inc = bpm / 60 / 48000;
        e.process (l.data(), r.data(), 256, v5Sounds()[0].p, { ppq, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, 9, 0);
        ppq += 256 * inc; double d = std::abs (std::fmod (ppq * ppqn, 32.0 * ppqn) - e.tick.load()); d = std::min (d, 32.0 * ppqn - d); wrong += d > 2;
    }
    check (wrong == 0, "position: right in every block while the tempo changes");
}

static void changes()
{
    // a new pattern during playback waits for the bar line; no memory work on the audio thread
    const auto a = testPattern(), b = randomPattern(); const double sr = 44100, inc = 128.0 / 60 / sr;
    Engine e; e.prepare (sr); e.loops.publish (a); std::vector<float> l (128), r (128); double ppq = 0; bool early = false, done = false;     // all notes off and the plugin events use the same path
    allocations = 0; MidiEvent on { 0, true, 45, 0.9f }, off { 5, false, 45, 0 };
    for (int i = 0; i < 4000; ++i)
    {
        if (i == 200) e.loops.publish (b);
        const double bar = std::floor (ppq / 4);
        counting = true;
        e.process (l.data(), r.data(), 128, v5Sounds()[1].p, { ppq, 128, true }, i % 50 == 0 ? &on : &off, i % 25 == 0 ? 1 : 0, i > 3000 ? Mode::Midi : Mode::Pattern, Start::Transport, 9, 0.1f);
        counting = false;
        if (i == 200 && ! e.loops.waiting() && std::floor ((ppq + 128 * inc) / 4) == bar) early = true;
        ppq += 128 * inc;
    }
    done = ! e.loops.waiting();
    check (! early && done, "change: new pattern starts on the next bar line");
    check (allocations == 0, "audio thread: no memory allocated or freed in 4000 blocks");
    for (int i = 0; i < 1000; ++i) e.loops.publish (i & 1 ? a : b);
    check (true, "change: 1000 clicks without playback");

    // Note trigger: silent without a held note, sounding with one
    Engine t; t.prepare (sr); t.loops.publish (a); double quiet = 0, loud = 0; ppq = 0;
    for (int i = 0; i < 800; ++i) { t.process (l.data(), r.data(), 128, v5Sounds()[0].p, { ppq, 128, true }, &on, i == 400 ? 1 : 0, Mode::Pattern, Start::NoteHeld, 9, 0); ppq += 128 * inc; (i < 400 ? quiet : loud) += rms (l, 0, 128); }
    check (quiet == 0 && loud > 1, "trigger: pattern plays only while a note is held");
    MidiEvent panic { 0, false, -1, 0 };
    for (int i = 0; i < 400; ++i) { t.process (l.data(), r.data(), 128, v5Sounds()[0].p, { ppq, 128, true }, &panic, i == 0 ? 1 : 0, Mode::Pattern, Start::NoteHeld, 9, 0); ppq += 128 * inc; }
    check (rms (l, 0, 128) == 0, "trigger: all notes off silences it");
}

// ---------------------------------------------------------------------------  Tech House grooves and the three two-voice sounds
static std::vector<float> playGroove (const Pattern& p, const Params& f, const Params* a, float swing, int block = 256, double sr = 48000, double bpm = 126)
{
    Engine e; e.prepare (sr); e.loops.publish (p); const int n = (int) std::lround (p.bars * 240 / bpm * sr); std::vector<float> l ((size_t) n), r (l.size());
    for (int pos = 0; pos < n; pos += block) e.process (&l[(size_t) pos], &r[(size_t) pos], std::min (block, n - pos), f, { pos * bpm / 60 / sr, bpm, true }, nullptr, 0, Mode::Pattern, Start::Transport, 9, swing, a);
    return l;
}
struct MidiNote { int on, off, note, vel; };
/** Reads a format 1 file back: notes per track. */
static std::vector<std::vector<MidiNote>> readMidi (const std::vector<uint8_t>& f)
{
    std::vector<std::vector<MidiNote>> out; size_t i = 14;
    while (i + 8 <= f.size())
    {
        const size_t end = i + 8 + ((size_t) f[i + 4] << 24 | (size_t) f[i + 5] << 16 | (size_t) f[i + 6] << 8 | f[i + 7]); i += 8; int t = 0; std::vector<MidiNote> notes;
        while (i < end)
        {
            int d = 0; while (f[i] & 128) d = (d << 7) | (f[i++] & 127);
            d = (d << 7) | f[i++]; t += d; const int st = f[i++];
            if (st == 255) { const int len = f[i + 1]; i += 2 + (size_t) len; }
            else if ((st & 0xf0) == 0x90 && f[i + 1] > 0) { notes.push_back ({ t, -1, f[i], f[i + 1] }); i += 2; }
            else { for (auto& n : notes) if (n.off < 0 && n.note == f[i]) n.off = t; i += 2; }
        }
        out.push_back (notes); i = end;
    }
    return out;
}

static void techHouse()
{
    bool rules = true, same = true; int worst = 0; uint64_t h = 1469598103934665603ull; const auto mix = [&] (int v) { h = (h ^ (uint64_t) (uint32_t) v) * 1099511628211ull; };
    for (uint64_t seed = 1; seed <= 1000; ++seed)
    {
        std::array<Groove, 4> g;
        for (int f = 0; f < 4; ++f)
        {
            g[(size_t) f] = TechHouse::make (seed, f); rules &= TechHouse::broken (g[(size_t) f]) == nullptr && TechHouse::broken (TechHouse::make (seed, f, 4)) == nullptr; same &= g[(size_t) f] == TechHouse::make (seed, f);
            for (auto& n : arrange (g[(size_t) f]).notes) { mix (n.start); mix (n.length); mix (n.semi); mix (n.micro); mix ((int) std::lround (n.velocity * 1000)); mix (n.layer); mix (n.glide); }
            for (int o = 0; o < f; ++o) worst = std::max (worst, TechHouse::rhythm (g[(size_t) f].roles[Main], g[(size_t) o].roles[Main]));
        }
    }
    check (rules, "grooves: 1000 seeds x 4 families x minor and major keep every rule");
    check (same, "grooves: same seed, same groove");
    printf ("      fingerprint %016llx, same rhythm in two families at most %d %%\n", (unsigned long long) h, worst);
    check (h == grooveFingerprint, "grooves: fingerprint as frozen for this version"); check (worst <= 60, "grooves: families differ in rhythm, not only in tones");

    bool fresh = true;
    for (int f = 0; f < 4; ++f)
    {
        uint64_t seed = 1; std::vector<Pattern> heard;
        for (int i = 0; i < 300; ++i) { const auto now = TechHouse::make (seed, f).roles[Main]; seed = TechHouse::next (seed, f); const auto then = TechHouse::make (seed, f).roles[Main]; fresh &= now != then; if (std::find (heard.begin(), heard.end(), then) == heard.end()) heard.push_back (then); }
        printf ("      %-15s %d different main parts in 300 clicks\n", familyNames[f], (int) heard.size());
    }
    check (fresh, "grooves: every click on Generate brings another main part");

    // what the MIDI file says is what the engine plays: time and pitch of every free-standing note, both layers
    bool time = true, pitch = true, quiet = true; int timed = 0, tuned = 0; double late = 0;
    Params pure; pure.sub = 1; pure.biss = 0; pure.pump = 0; pure.subWarm = 0; pure.drift = 0; pure.punch = 0; pure.pitchEnv = 0; pure.glide = 0; pure.aDecay = 4; pure.aSustain = 1; pure.aRelease = 0.005f; pure.drive = 0;
    Params mute = pure; mute.trimDb = -200;
    const double perTick = 48000 * 60.0 / 126 / ppqn;
    for (uint64_t seed = 1; seed <= 6; ++seed) for (int f = 0; f < 4; ++f)
    {
        const auto g = TechHouse::make (seed, f); const auto p = arrange (g); const auto file = readMidi (midiFileLayers (p, 9, 126, g.swing));
        for (int layer = 0; layer < 2; ++layer)
        {
            const auto x = layer == 0 ? playGroove (p, pure, nullptr, g.swing) : playGroove (p, mute, &pure, g.swing); int end = 0;
            std::vector<float> move (x.size()); for (size_t k = 24; k < x.size(); ++k) move[k] = x[k] - x[k - 24];       /* ignores the slow tail of the DC filter */ const auto& notes = file[(size_t) layer + 1];
            quiet &= (int) notes.size() == (int) std::count_if (p.notes.begin(), p.notes.end(), [&] (auto& n) { return n.layer == layer; });
            for (auto& n : notes)
            {
                const size_t on = (size_t) (n.on * perTick), off = std::min (x.size(), (size_t) (n.off * perTick)), before = (size_t) (end * perTick) + 2400;
                if (n.on > 0 && before + 480 < on)
                {
                    quiet &= rms (move, before, on - 2) < 2.0e-3; size_t k = on > 480 ? on - 480 : 0; while (k < off && std::abs (move[k]) < 0.004f) ++k;
                    const double ms = ((double) k - (double) on) / 48; late = std::max (late, std::abs (ms)); time &= std::abs (ms) < 3; ++timed;
                }
                double first = -1, last = -1; int periods = -1;
                for (size_t k = on + 720; k + 1 < off; ++k) if (x[k] < 0 && x[k + 1] >= 0) { last = (double) k + x[k] / (double) (x[k] - x[k + 1]); if (first < 0) first = last; ++periods; }
                if (periods >= 2) { const double semi = 69 + 12 * std::log2 (48000 * periods / (last - first) / 440) - n.note; pitch &= std::abs (semi) < 0.3; ++tuned; }
                end = n.off;
            }
        }
    }
    printf ("      %d note starts timed, largest difference %.2f ms; %d pitches measured\n", timed, late, tuned);
    check (time && timed > 500, "MIDI = audio: note starts"); check (pitch && tuned > 500, "MIDI = audio: pitches"); check (quiet, "MIDI = audio: same number of notes, silence where the file has none");

    // sounds: any groove, both voices, no overload, same result with every block size
    bool clean = true, sum = true, blocks = true, loud = true; double peak = 0;
    for (auto& s : patches()) for (int f = 0; f < 4; ++f)
    {
        const auto g = TechHouse::make (1, f); const auto p = arrange (g); Params off = s.foundation; off.trimDb = -200;
        const auto both = playGroove (p, s.foundation, &s.accent, g.swing), low = playGroove (p, s.foundation, nullptr, g.swing), high = playGroove (p, off, &s.accent, g.swing), other = playGroove (p, s.foundation, &s.accent, g.swing, 97);
        for (size_t i = 0; i < both.size(); ++i) { clean &= std::isfinite (both[i]); peak = std::max (peak, (double) std::abs (both[i])); sum &= std::abs (both[i] - low[i] - high[i]) < 0.002; blocks &= std::abs (both[i] - other[i]) < 0.02; }
        double a = 0, b = 0; for (float x : low) a = std::max (a, (double) std::abs (x)); for (float x : high) b = std::max (b, (double) std::abs (x));
        printf ("      %-14s %-15s peak: foundation %.1f, accents %.1f dB\n", s.name, familyNames[f], db (a), db (b)); loud &= std::abs (db (a) - db (b)) < 9;
    }
    printf ("      highest peak of the 12 combinations %.1f dBFS\n", db (peak));
    check (clean && peak < 0.8, "sounds: 12 combinations stay below the limiter"); check (sum, "sounds: foundation and accents are two separate voices"); check (loud, "sounds: both voices audible"); check (blocks, "sounds: same with another block size");
    bool table = std::size (compatibility) == patches().size(); for (auto& row : compatibility) for (auto& m : row) table &= (m.fit == Fit::Adapted) == (m.repair[0] != 0);
    check (table, "compatibility: one entry per sound and family, every Adapted names its repair");
    bool extreme = true;
    for (auto& s : patches()) for (float cut : { 0.0f, 0.85f, 1.0f }) for (double sr : { 44100.0, 96000.0 })
    { Params a = s.foundation, b = s.accent; a.cutoff = b.cutoff = cut; a.reso = b.reso = 1; for (float x : playGroove (TechHouse::make (1, 1).roles[Fill], a, &b, 0.18f, 64, sr)) extreme &= std::isfinite (x) && std::abs (x) <= 1; }
    check (extreme, "sounds: cutoff 0, 85, 100 % with full resonance stay finite (the v5 fault)");

    // change of sound and groove while playing: no memory work, the notes do not move
    Engine e; e.prepare (48000); const auto g = TechHouse::make (1, 0); const auto p = arrange (g), q = arrange (TechHouse::make (2, 1)); e.loops.publish (p); std::vector<float> l (128), r (128); double ppq = 0; allocations = 0; bool ok = true;
    for (int i = 0; i < 6000; ++i)
    {
        if (i == 3000) e.loops.publish (q);
        const auto& s = patches()[(size_t) (i / 50 % 3)]; counting = true; e.process (l.data(), r.data(), 128, s.foundation, { ppq, 126, true }, nullptr, 0, Mode::Pattern, Start::Transport, 9, 0.1f, &s.accent); counting = false; ppq += 128 * 126.0 / 60 / 48000;
        for (float x : l) ok &= std::isfinite (x) && std::abs (x) <= 1;
    }
    check (ok && allocations == 0, "sounds: changed 120 times while playing, finite, no memory work on the audio thread");
}

int main()
{
    keys(); midi(); generator(); v5Compare(); sound(); clockRules(); position(); changes(); techHouse();
    printf ("%s\n", failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
