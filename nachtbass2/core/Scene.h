#pragma once
// A Scene is everything one click produces. It keeps its notes, so a saved song never depends on the generator.
#include <array>
#include <cstdint>
#include <string>
#include "Pattern.h"

namespace nb2
{
enum Role { Main = 0, Response, Variation, Fill, numRoles };
enum Family { OffbeatAnchor = 0, GhostRoller, LatePush, OneGap, numFamilies };
constexpr const char* familyNames[] { "Offbeat Anchor", "Ghost Roller", "Late Push", "One Gap" };

struct Scene
{
    std::array<Pattern, numRoles> roles;     // one bar each
    std::string form = "ABACABAD";           // one letter per bar
    uint64_t seed = 0;
    int library = 0;                         // generator version that made the notes
    int family = 0, sound = 0;
    std::vector<std::string> why;            // the musical decisions, in order
    bool operator== (const Scene&) const = default;
};

/** All roles in a row, as they are played and exported. A note may ring into the next bar until the next note. */
inline Pattern arrange (const Scene& s)
{
    Pattern out;
    out.bars = (int) s.form.size();
    for (size_t b = 0; b < s.form.size(); ++b)
        for (auto n : s.roles[(size_t) std::clamp (s.form[b] - 'A', 0, 3)].notes) { n.start += (int) b * barTicks; out.notes.push_back (n); }
    for (size_t i = 0; i < out.notes.size(); ++i)
    {
        auto& n = out.notes[i];
        const int next = i + 1 < out.notes.size() ? out.notes[i + 1].start : out.bars * barTicks + out.notes[0].start;
        n.length = std::min (n.length, next - n.start);
        if (n.start + n.length != next || i + 1 == out.notes.size()) n.glide = false;
    }
    return out;
}
} // namespace nb2
