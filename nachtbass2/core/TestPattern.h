#pragma once
// A technical pattern for phase 0, not music. Every bar is recognisable, so a wrong song position is audible:
// bars 1 to 7 play offbeats with ghost notes, bar 5 sits three semitones higher, bar 8 slides down to the start.
#include "Pattern.h"

namespace nb2
{
inline Pattern testPattern()
{
    Pattern p; p.bars = 8;
    const auto add = [&p] (int bar, int step, int length, int semi, float velocity, bool glide = false)
    {
        Note n;
        n.start = bar * barTicks + step * stepTicks; n.length = length * stepTicks; n.semi = semi; n.velocity = velocity;
        n.accent = velocity > 0.9f; n.ghost = velocity < 0.5f; n.glide = glide;
        p.notes.push_back (n);
    };
    for (int b = 0; b < 8; ++b)
    {
        const int root = b == 4 ? 3 : 0;
        add (b, 2, 2, root, 1.0f);
        add (b, 5, 1, root, 0.33f);
        add (b, 6, 2, root, 1.0f);
        if (b < 7) { add (b, 9, 1, root, 0.33f); add (b, 10, 2, root, 1.0f); add (b, 14, 1, root, 0.7f); }
        else { add (b, 10, 2, 7, 1.0f, true); add (b, 12, 2, 3, 0.8f, true); add (b, 14, 2, -2, 0.9f); }
    }
    return p;
}
} // namespace nb2
