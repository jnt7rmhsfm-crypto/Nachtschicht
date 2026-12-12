#pragma once
#include "Pattern.h"

namespace ns
{
/** Creates musical 8-bar patterns that fit the role of the current sound.
    The structure is always: 2-bar motif (call) -> repeat -> repeat -> answer,
    following a dark house/techno chord progression. */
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
    };

    Pattern generate (const Options&, const Pattern* previous, juce::Random&);
    Pattern mutate   (const Pattern&, const Options&, juce::Random&);

private:
    struct Hit { int step; int length; };
    using Group = std::vector<int>;   // degrees sounding together

    std::vector<Hit> makeRhythm (const Options&, juce::Random&);
    std::vector<Group> makePitches (const std::vector<Hit>&, const Options&, juce::Random&);
    std::array<int, 4> chooseProgression (juce::Random&, Role);

    std::array<int, 4> progression { 0, 0, 5, 6 };
    bool ninths = false;
};
} // namespace ns
