#pragma once
// Notes on a 960 ticks per beat grid, and the timing rules shared by sequencer and MIDI export.
#include <algorithm>
#include <vector>

namespace nb2
{
constexpr int ppqn = 960, stepTicks = ppqn / 4, barTicks = ppqn * 4;

struct Note
{
    int start = 0, length = stepTicks;   // ticks, on the grid
    int micro = 0;                       // ticks the note is played late (+) or early (-)
    int semi = 0;                        // relative to the root
    float velocity = 0.75f;
    bool accent = false, ghost = false, glide = false;   // glide: slides into the next note
    int layer = 0;                       // 0 foundation, 1 accent: a bass of its own with its own voice
    bool operator== (const Note&) const = default;
};

struct Pattern
{
    int bars = 1;
    std::vector<Note> notes;
    bool operator== (const Pattern&) const = default;
};

/** MIDI root for a key. lowestSemi is the phrase's lowest note: if that gets too low, the whole phrase
    moves up an octave. Single notes never fold, so the contour is the same in all twelve keys. */
inline int rootFor (int lowestSemi, int keyPc)
{
    constexpr int lowestRoot = 28, lowestNote = 23;      // E1, B0
    int root = lowestRoot + ((keyPc - lowestRoot) % 12 + 12) % 12;
    while (root + lowestSemi < lowestNote) root += 12;
    return root;
}
inline int lowestSemi (const Pattern& p)
{
    int low = 0;
    for (auto& n : p.notes) low = std::min (low, n.semi);
    return low;
}

/** Played start and end in ticks. Generator, sequencer and MIDI export all use these two. */
inline int onTick (const Note& n, float swing)
{
    const bool odd = (n.start / stepTicks) & 1;
    return std::max (0, n.start + n.micro + (odd ? (int) (swing * 0.5f * (float) stepTicks) : 0));
}
inline int offTick (const Note& n, float swing)
{
    const int on = onTick (n, swing);
    if (n.glide) return on + n.length + stepTicks / 4;   // overlaps the next note
    const int gap = std::min (34, n.length / 6);
    return std::max (on + 20, n.start + n.length - gap);
}
} // namespace nb2
