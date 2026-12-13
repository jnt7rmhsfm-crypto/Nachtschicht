#pragma once
#include "Pattern.h"

namespace ns
{
/** Builds 8-bar patterns from hand-written groove templates in the style of
    dark, groovy house / tech house: offbeat and rolling basslines, sparse chord
    stabs, short 2-4 note hooks. Randomness only chooses between templates and
    small variations, so the result always stays in the vibe.
    Form: motif (bars 1-2) -> repeat (3-4) -> repeat (5-6) -> answer (7-8). */
class Generator
{
public:
    struct Options
    {
        Role  role = Role::Pluck;
        int   scale = 0;
        int   groove = 1;
        float density = 0.5f;
        bool  lockRhythm = false;
        bool  lockNotes = false;
        int   form = 0;        // 0 auto, 1 = 2 bars, 2 = 4 bars, 3 = 8 bars
        float arc = 0.3f;      // tension: thinner first half
        int   chords = 0;      // shared chord progression (chordNames)
        int   style = 0;       // ns::Style of the preset (instrument-specific patterns)
        // what the sound does, so the rhythm fits it
        float ring = 0.4f;     // how long a note rings out (s); 2 = sustained
        bool  acid = false;    // resonant + slides
        bool  glide = false;   // mono / legato with glide
        juce::String families; // curated presets: only riffs of these families fit the sound
    };

    Pattern generate (const Options&, const Pattern* previous, juce::Random&);
    Pattern mutate   (const Pattern&, const Options&, juce::Random&);

    struct Hit { int step; int length; std::vector<int> degrees; bool slide = false; bool accent = false; int fx = 0; int chroma = 0; bool soft = false; };

private:
    std::vector<Hit> build (const Options&, juce::Random&);
    std::array<int, 8> progression {};
    std::vector<int> recentRiffs;
    int curatedTurn = 0;
    bool lively = false;          // tech house riffs ('t'): groove dynamics and ghost notes          // curated sounds: dice walks through their ideas in order
    bool buildFromRiff (const Options&, juce::Random&, std::vector<Hit>&, float density, bool shortSound, bool longSound);
};
} // namespace ns
