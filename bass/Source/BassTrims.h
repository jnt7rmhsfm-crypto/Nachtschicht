#pragma once
#include <vector>
namespace nb
{
// Loudness match per preset in dB (measured offline with tools/render.cpp, target -15 dB RMS at Cutoff 50 %).
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t { -3.18f, -0.52f, -3.69f, -2.28f, 1.11f, -3.16f, -2.24f, -0.69f, 0.23f, -1.90f, -2.47f, 2.17f, -4.54f, 1.88f, -1.62f, -1.29f, 0.53f, -2.45f, 0.61f, 0.28f, -2.91f, -2.42f, 1.22f, -2.34f, 1.00f, -2.93f, 1.12f, -2.17f, -4.80f, -4.89f, -1.62f, -2.12f, -0.38f, -0.55f, -0.79f, 1.11f, -2.43f, 2.89f };
    return t;
}
} // namespace nb
