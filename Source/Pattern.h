#pragma once
#include <vector>
#include <array>
#include <juce_core/juce_core.h>
#include "Params.h"

namespace ns
{
/** Instrument families that get their own, idiomatic pattern templates. */
enum Style { StyleDefault = 0, StyleGuitar, StyleClav, StyleHorns, StyleDisco, StyleOrgan, StyleRhodes, StyleJuno, StyleDonk, StyleWhistle, StyleCowbell, StyleTalk };

constexpr int stepsPerBar = 16;
constexpr int numBars = 8;
constexpr int patternSteps = stepsPerBar * numBars;   // 128 sixteenths
constexpr double patternBeats = patternSteps / 4.0;     // 32 quarter notes

/** One note of the 8-bar pattern. Pitch is stored as a scale degree so that
    changing key or scale re-maps the melody musically instead of breaking it. */
struct Note
{
    int   step = 0;       // 0..127 (16th notes)
    int   length = 1;     // in 16ths
    int   degree = 0;     // scale degree relative to root, may be negative / > scale size
    float velocity = 0.9f;
    bool  accent = false;
    bool  slide = false;
    int   fx = 0;         // ear candy flags, see NoteFx
    int   chroma = 0;     // extra semitones: chromatic neighbour / leading tone outside the scale
};

enum NoteFx { fxThrow = 1, fxRatchet = 2, fxDrop = 4, fxOctave = 8, fxGhost = 16 };

struct Pattern
{
    std::vector<Note> notes;
    Role role = Role::Pluck;
};

// ----- Scales --------------------------------------------------------------
inline const std::vector<int>& scaleIntervals (int scale)
{
    static const std::vector<std::vector<int>> s {
        { 0, 2, 3, 5, 7, 8, 10 },   // Moll
        { 0, 2, 3, 5, 7, 9, 10 },   // Dorisch
        { 0, 1, 3, 5, 7, 8, 10 },   // Phrygisch
        { 0, 2, 3, 5, 7, 8, 11 },   // Harmonisch Moll
        { 0, 3, 5, 7, 10 },         // Moll Pentatonik
        { 0, 2, 4, 5, 7, 9, 11 },   // Dur
        { 0, 2, 4, 5, 7, 9, 10 } }; // Mixolydisch
    return s[(size_t) juce::jlimit (0, (int) s.size() - 1, scale)];
}

inline int degreeToSemitone (int degree, int scale)
{
    const auto& iv = scaleIntervals (scale);
    const int n = (int) iv.size();
    int oct = degree >= 0 ? degree / n : -((-degree + n - 1) / n);
    int idx = degree - oct * n;
    return oct * 12 + iv[(size_t) idx];
}

/** Base MIDI note for a role (root = C) before key and octave are added. */
inline int roleBaseNote (Role r)
{
    switch (r)
    {
        case Role::Bass:   return 36;
        case Role::Chords: return 55;
        case Role::Stabs:  return 57;
        case Role::Pad:    return 53;
        case Role::Pluck:  return 67;
        case Role::Lead:   return 67;
        case Role::Arp:    return 64;
        case Role::FX:     return 60;
        case Role::Perc:   return 60;
    }
    return 60;
}

inline int notePitch (const Note& n, Role role, int key, int scale, int octave, int transpose)
{
    int root = key > 6 ? key - 12 : key;   // keep everything in a sensible register
    return juce::jlimit (0, 127, roleBaseNote (role) + root + octave * 12 + transpose + degreeToSemitone (n.degree, scale) + n.chroma);
}

// ----- (de)serialisation into the plugin state --------------------------------
inline juce::ValueTree patternToTree (const Pattern& p)
{
    juce::ValueTree t ("PATTERN");
    t.setProperty ("role", (int) p.role, nullptr);
    for (auto& n : p.notes)
    {
        juce::ValueTree c ("N");
        c.setProperty ("s", n.step, nullptr);  c.setProperty ("l", n.length, nullptr);
        c.setProperty ("d", n.degree, nullptr); c.setProperty ("v", n.velocity, nullptr);
        c.setProperty ("a", n.accent, nullptr); c.setProperty ("g", n.slide, nullptr);
        c.setProperty ("f", n.fx, nullptr);
        if (n.chroma != 0) c.setProperty ("c", n.chroma, nullptr);
        t.appendChild (c, nullptr);
    }
    return t;
}

inline Pattern patternFromTree (const juce::ValueTree& t)
{
    Pattern p;
    p.role = (Role) (int) t.getProperty ("role", (int) Role::Pluck);
    for (auto c : t)
    {
        Note n;
        n.step = c["s"]; n.length = c["l"]; n.degree = c["d"];
        n.velocity = (float) (double) c["v"]; n.accent = c["a"]; n.slide = c["g"]; n.fx = c.getProperty ("f", 0); n.chroma = c.getProperty ("c", 0);
        p.notes.push_back (n);
    }
    return p;
}
} // namespace ns
