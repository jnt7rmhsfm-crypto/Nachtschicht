#pragma once
// Written by testbench/bench.py header. Which foundation sound carries which groove family, from measured criteria, not from listening.
// Native: unchanged. Adapted: needs the named repair. Experimental: a core idea of the family gets lost. Criteria: docs/TESTBENCH.md.
namespace nb2
{
enum class Fit { Native, Adapted, Experimental };
struct Match { Fit fit; const char* repair; };
/** [sound as in patches()][family as in familyNames] */
inline constexpr Match compatibility[3][4]
{
    { { Fit::Native, "" }, { Fit::Native, "" }, { Fit::Native, "" }, { Fit::Native, "" } },      // Tight Punch
    { { Fit::Native, "" }, { Fit::Adapted, "Velocity staerker auf Lautstaerke legen" }, { Fit::Native, "" }, { Fit::Native, "" } },      // Dirty Groove
    { { Fit::Native, "" }, { Fit::Native, "" }, { Fit::Native, "" }, { Fit::Native, "" } },      // Organ / Pluck
};
} // namespace nb2
