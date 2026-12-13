#pragma once
#include <vector>
namespace nb
{
// Loudness match per preset in dB (measured offline with tools/render.cpp, target -15 dB RMS at Cutoff 50 %).
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t { -1.06f, 0.38f, -3.20f, -1.74f, 3.50f, -0.95f, -0.73f, 1.68f, 3.47f, 0.36f, -0.21f, 3.22f, -3.62f, 3.50f };
    return t;
}
} // namespace nb
