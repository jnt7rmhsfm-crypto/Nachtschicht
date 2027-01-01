#pragma once
// Sequencer + voice + pump. Follows the host position, allocates nothing and takes no locks.
#include <atomic>
#include <memory>
#include "Pattern.h"
#include "Synth.h"

namespace nb2
{
struct MidiEvent { int offset; bool on; int note; float velocity; };   // on = false, note = -1: all notes off
struct Transport { double ppq = 0, bpm = 128; bool running = false; double beats = 0; };   // ppq at the first sample; beats = block length from Clock, 0 = from bpm
enum class Mode { Pattern = 0, Midi = 1 };
enum class Start { NoteHeld = 0, Transport = 1 };

/** Where the pattern is, in beats. Follow: the song position. Free: keeps running through jumps and
    short song loops, but always stays on the host's beat within the bar.
    Hosts report the position with small errors. Those are no jumps: the clock never steps, it runs a little
    faster or slower until it fits again. Only a difference above maxDrift is a real jump. */
class Clock
{
public:
    static constexpr double maxDrift = 0.1;      // beats, 47 ms at 128 BPM
    std::atomic<int> jumps { 0 };                // for the display
    std::atomic<double> largestDrift { 0 };
    double beats = 0;                            // length of the current block after correction

    void reset() { next = 0; ran = false; jumps = 0; largestDrift = 0; }
    double advance (bool follow, bool hostRuns, double hostPpq, double blockBeats, double beatsPerBar = 4)
    {
        double now = next;
        beats = blockBeats;
        if (hostRuns && ! ran) now = hostPpq;
        else if (hostRuns)
        {
            const double off = follow ? hostPpq - now : std::remainder (hostPpq - now, beatsPerBar);
            if (std::abs (off) > maxDrift) { now += off; jumps.fetch_add (1, std::memory_order_relaxed); }
            else
            {
                beats += std::clamp (off * 0.1, -0.5 * blockBeats, 0.5 * blockBeats);
                if (std::abs (off) > largestDrift.load (std::memory_order_relaxed)) largestDrift.store (std::abs (off), std::memory_order_relaxed);
            }
        }
        ran = hostRuns;
        next = now + beats;
        return now;
    }
private:
    double next = 0; bool ran = false;
};

/** The arranged notes in a fixed-size block, ready for the audio thread. */
struct Loop
{
    static constexpr int maxNotes = 512;
    std::array<Note, maxNotes> notes {};
    int count = 0, ticks = barTicks * 8;
    int semiLow = 0;
    explicit Loop (const Pattern& p)
    {
        count = std::min ((int) p.notes.size(), maxNotes);
        for (int i = 0; i < count; ++i) notes[(size_t) i] = p.notes[(size_t) i];
        semiLow = lowestSemi (p);
        ticks = std::max (1, p.bars) * barTicks;
    }
    int root (int keyPc) const { return rootFor (semiLow, keyPc); }
};

/** Hands finished loops from the message thread to the audio thread without locks. Old loops come back to be deleted. */
class LoopSwap
{
public:
    ~LoopSwap() { delete next.exchange (nullptr); collect(); delete live; }
    void publish (const Pattern& p) { collect(); delete next.exchange (new Loop (p), std::memory_order_acq_rel); }   // message thread
    void collect() { for (auto& b : bin) delete b.exchange (nullptr, std::memory_order_acq_rel); }                    // message thread
    bool waiting() const { return next.load (std::memory_order_relaxed) != nullptr; }
    const Loop* current() const { return live; }
    /** Audio thread. False when nothing is waiting or the bin is still full (then it is tried again later). */
    bool take()
    {
        std::atomic<Loop*>* slot = nullptr;
        for (auto& b : bin) if (b.load (std::memory_order_acquire) == nullptr) { slot = &b; break; }
        if (slot == nullptr) return false;
        auto* n = next.exchange (nullptr, std::memory_order_acq_rel);
        if (n == nullptr) return false;
        slot->store (live, std::memory_order_release);
        live = n;
        return true;
    }
private:
    std::atomic<Loop*> next { nullptr };
    std::array<std::atomic<Loop*>, 4> bin {};
    Loop* live = nullptr;
};

class Engine
{
public:
    LoopSwap loops;
    std::atomic<int> tick { -1 };        // for the running light

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        voice = Voice(); voice.prepare (sr);
        chorus = Chorus();
        pumpGain = 1; dcX = dcY = 0; cutoff = -1; gainDb = -1000;
        cutoffCoef = 1 - std::exp (-1 / (0.012f * sr)); pumpCoef = 1 - std::exp (-1 / (0.0025f * sr));
        silentFor = chorusTail; wasSilent = true; held = {}; gateOn = false; offTickAbs = -1; expected = -1; grace = 0; prevGlide = false;
    }

    void process (float* L, float* R, int num, const Params& p, const Transport& tr, const MidiEvent* midi, int numMidi,
                  Mode mode, Start start, int key, float swing)
    {
        const double ppqInc = tr.beats > 0 && num > 0 ? tr.beats / num : tr.bpm / 60.0 / sr;
        if (cutoff < 0) cutoff = p.cutoff;
        if (p.volumeDb + p.trimDb != gainDb) { gainDb = p.volumeDb + p.trimDb; outGain = std::pow (10.0f, gainDb / 20.0f); }
        const float pumpInv = 1.0f / std::max (p.pumpLen, 0.05f);
        if (mode != lastMode) { voice.kill(); held = {}; lastMode = mode; gateOn = false; }
        if (loops.current() == nullptr) loops.take();
        if (expected >= 0 && std::abs (tr.ppq - expected) > 0.01) jumped = true;
        if (swing != lastSwing) { lastSwing = swing; cursorValid = false; }
        int mi = 0;
        for (int i = 0; i < num; ++i)
        {
            while (mi < numMidi && midi[mi].offset <= i) { handleMidi (midi[mi++], mode, p); }
            const double ppq = tr.ppq + i * ppqInc;
            if (mode == Mode::Pattern) sequence (ppq, p, tr, start, key, swing);

            cutoff += (p.cutoff - cutoff) * cutoffCoef;
            if (voice.isActive()) silentFor = 0;
            else if (silentFor >= chorusTail) { L[i] = R[i] = 0; dcX = dcY = 0; wasSilent = true; continue; }
            else ++silentFor;
            float sub, bite; voice.render (p, cutoff, sub, bite);
            float cl = bite, cr = bite;
            if (p.chorus > 0.001f) chorus.process (bite, cl, cr, p.chorus, sr);
            const float x = sub + 0.5f * (cl + cr), side = 0.5f * (cl - cr);

            float target = 1;
            if (p.pump > 0.001f)
            {
                const float t = std::min ((float) (ppq - std::floor (ppq)) * pumpInv, 1.0f);
                target = 1 - p.pump * 0.92f * (1 - t * t * (3 - 2 * t));
            }
            if (wasSilent) { pumpGain = target; wasSilent = false; }
            pumpGain += (target - pumpGain) * pumpCoef;
            const float in = x * pumpGain, y = in - dcX + 0.9995f * dcY; dcX = in; dcY = y;
            const float m = y * outGain, s = side * pumpGain * outGain;
            L[i] = clip (m + s); R[i] = clip (m - s);
        }
        expected = tr.ppq + num * ppqInc;
        tick.store (gateOn && loops.current() != nullptr ? shownTick : -1, std::memory_order_relaxed);
    }

private:
    static float clip (float o) { return std::abs (o) > 0.8f ? (o > 0 ? 1.0f : -1.0f) * (0.8f + 0.2f * fastTanh ((std::abs (o) - 0.8f) * 5)) : o; }

    /** Notes that are down, oldest first. Fixed size: a 17th key replaces the oldest. */
    struct Held
    {
        std::array<int, 16> n {}; int count = 0;
        void remove (int note) { int w = 0; for (int i = 0; i < count; ++i) if (n[(size_t) i] != note) n[(size_t) w++] = n[(size_t) i]; count = w; }
        void add (int note) { remove (note); if (count == 16) remove (n[0]); n[(size_t) count++] = note; }
        int top() const { return count > 0 ? n[(size_t) count - 1] : -1; }
    };

    void handleMidi (const MidiEvent& e, Mode mode, const Params& p)
    {
        const int before = held.top();
        if (e.on) held.add (e.note); else if (e.note < 0) held = {}; else held.remove (e.note);
        const int now = held.top();
        if (mode == Mode::Pattern)
        {
            if (now < 0 && before >= 0) grace = (int) (0.004f * sr);       // FL re-triggers looped notes: bridge the gap
            if (now >= 0) lastTrigger = now;
            return;
        }
        if (e.on) { voice.noteOn (e.note, (float) e.note, e.velocity, before >= 0 && p.glide > 0, p); playVel = e.velocity; }
        else if (now < 0) voice.kill();
        else if (now != before) voice.noteOn (now, (float) now, playVel, true, p);
    }

    void sequence (double ppq, const Params& p, const Transport& tr, Start start, int key, float swing)
    {
        if (grace > 0) --grace;
        const bool gate = start == Start::Transport ? tr.running : held.count > 0 || grace > 0;
        if (! gate) { if (gateOn) { voice.kill(); gateOn = false; offTickAbs = -1; } jumped = false; return; }
        const double now = ppq * ppqn;
        if (! gateOn || jumped)
        {
            if (gateOn) voice.kill();
            offTickAbs = -1; cursorValid = false; prevGlide = false;
            if (! gateOn && loops.waiting()) loops.take();
            gateOn = true; jumped = false; lastBar = (int64_t) std::floor (now / barTicks);
        }
        // a new loop starts on the next bar line
        if (now >= (double) (lastBar + 1) * barTicks)
        {
            lastBar = (int64_t) std::floor (now / barTicks);
            if (loops.waiting() && loops.take()) cursorValid = false;
        }
        if (offTickAbs >= 0 && now >= offTickAbs) { voice.noteOff (noteId); offTickAbs = -1; }
        const Loop* lp = loops.current();
        if (lp == nullptr || lp->count == 0) return;
        if (! cursorValid) seek (*lp, now, swing);
        shownTick = (int) (now - std::floor (now / lp->ticks) * lp->ticks);
        while (now >= nextOn - 1.0e-6)
        {
            const Note& n = lp->notes[(size_t) cursor];
            const int transpose = start == Start::NoteHeld && lastTrigger >= 0 ? lastTrigger - 9 : 0;      // A = the key as set
            const int root = lp->root (((key + transpose) % 12 + 12) % 12);
            voice.noteOn (++noteId, (float) (root + n.semi), n.velocity, prevGlide && voice.isActive(), p);
            prevGlide = n.glide;
            offTickAbs = nextOn + offTick (n, swing) - onTick (n, swing);
            if (++cursor == lp->count) { cursor = 0; lap += lp->ticks; }
            nextOn = lap + onTick (lp->notes[(size_t) cursor], swing);
        }
    }

    void seek (const Loop& lp, double now, float swing)
    {
        lap = std::floor (now / lp.ticks) * lp.ticks;
        cursor = 0;
        while (cursor < lp.count && lap + onTick (lp.notes[(size_t) cursor], swing) < now - 1.0) ++cursor;
        if (cursor == lp.count) { cursor = 0; lap += lp.ticks; }
        nextOn = lap + onTick (lp.notes[(size_t) cursor], swing);
        cursorValid = true;
    }

    static constexpr int chorusTail = 4096;
    float sr = 44100;
    Voice voice; Chorus chorus; Held held;
    Mode lastMode = Mode::Pattern;
    float pumpGain = 1, dcX = 0, dcY = 0, cutoff = -1, cutoffCoef = 0, pumpCoef = 0, gainDb = -1000, outGain = 1, lastSwing = -1, playVel = 0.8f;
    int silentFor = chorusTail, grace = 0, noteId = 1000, lastTrigger = -1, cursor = 0, shownTick = 0;
    bool wasSilent = true, gateOn = false, jumped = false, cursorValid = false, prevGlide = false;
    double expected = -1, offTickAbs = -1, nextOn = 0, lap = 0;
    int64_t lastBar = 0;
};
} // namespace nb2
