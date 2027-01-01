#pragma once
// The only place that knows which filter is used. A filter offers four functions:
//   prepare (sampleRate, controlBlock)   reset()   setParams (type, hz, resonance)   process (x)
// Types: 0 Ladder, 1 Cascade, 2 Bite, 3 SEM, 4 Bandpass, 5 Acid.
// setParams must be called in every control block, process once per sample.
//
// NB2_OWN_FILTER=0 (default): models of the Surge Synth Team (sst-filters, GPL-3.0).
// NB2_OWN_FILTER=1: own filter below, no third-party code. It proves that the filter can be exchanged;
// it is a plain, clean filter and NOT a finished replacement for the character of the six models.
#ifndef NB2_OWN_FILTER
 #define NB2_OWN_FILTER 0
#endif

#include <algorithm>
#include <cmath>

namespace nb2
{
/** Two state variable stages (trapezoidal integration) with a soft limited feedback path. */
class OwnFilter
{
public:
    void prepare (float sampleRate, int controlBlock) { sr = sampleRate; step = 1.0f / (float) std::max (controlBlock, 1); reset(); }
    void reset() { z[0] = z[1] = z[2] = z[3] = 0; primed = false; }
    void setParams (int type, float hz, float resonance)
    {
        const float target = std::tan (3.14159265f * std::min (hz / sr, 0.45f));
        if (! primed) { g = target; primed = true; }
        gStep = (target - g) * step;
        k = 1.9f - 1.8f * std::clamp (resonance, 0.0f, 0.98f);
        band = type == 4; twoStages = type == 0 || type == 1 || type == 5;
    }
    float process (float x)
    {
        g += gStep;
        x = stage (x, z[0], z[1], k, band);
        return twoStages ? stage (x, z[2], z[3], 1.4f, false) : x;
    }
private:
    float stage (float x, float& a, float& b, float damp, bool bandOut) const
    {
        const float h = (x - (damp + g) * a - b) / (1 + g * (g + damp));
        const float bp = g * h + a, lp = g * bp + b;
        a = std::clamp (g * h + bp, -4.0f, 4.0f); b = std::clamp (g * bp + lp, -4.0f, 4.0f);
        return bandOut ? bp * damp : lp;
    }
    float sr = 88200, step = 1, g = 0.1f, gStep = 0, k = 1.4f, z[4] {};
    bool primed = false, band = false, twoStages = true;
};
} // namespace nb2

#if NB2_OWN_FILTER
namespace nb2 { using Filter = OwnFilter; }
#else
#include "AnalogFilter.h"
namespace nb2
{
class SurgeFilter
{
public:
    void prepare (float sampleRate, int controlBlock) { f.prepare (sampleRate, controlBlock); }
    void reset() { f.reset(); }
    void setParams (int type, float hz, float resonance)
    {
        static constexpr int types[] { 4, 7, 8, 6, 2, 5 };
        f.setParams (types[std::clamp (type, 0, 5)], hz, resonance);
    }
    float process (float x) { float r = 0; f.process (x, r); return x; }
private:
    ns::AnalogFilter f;
};
using Filter = SurgeFilter;
}
#endif
