#pragma once
#include <vector>
namespace nb
{
// Loudness match per preset in dB (measured offline with tools/render.cpp, target -15 dB RMS at Cutoff 50 %).
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t { -3.18f, -0.52f, -3.69f, -2.28f, 1.11f, -3.16f, -2.24f, -0.69f, 0.23f, -1.90f, -2.47f, 2.17f, -4.54f, 1.88f, -1.62f, -3.23f, 0.53f, -2.45f, -2.77f, -0.60f, -4.82f, -2.46f, -1.18f, -3.30f, 1.78f, -2.84f, -2.59f, -1.83f, -4.30f, -8.69f, -2.16f, -1.64f, -5.40f, 0.42f, -4.19f, -2.12f, -2.95f, 1.60f, 2.06f, -3.61f, -1.06f, 1.20f };
    return t;
}
} // namespace nb
