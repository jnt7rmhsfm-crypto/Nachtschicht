#pragma once
#include <vector>
namespace nb
{
// Loudness match per preset in dB (measured offline with tools/render.cpp, target -15 dB RMS at Cutoff 50 %).
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t { -3.18f, -0.52f, -3.69f, -2.28f, 1.11f, -3.16f, -2.24f, -0.69f, 0.23f, -1.90f, -2.47f, 2.17f, -4.54f, 1.88f, -1.62f, -3.23f, 0.53f, -2.45f, -2.77f, 0.29f, -3.81f, -2.02f, -5.86f, -1.61f, -2.64f, -2.02f, -1.86f, -0.60f, -4.82f, -2.46f, -1.18f, -3.30f, 1.78f, -1.39f, -3.71f, -0.73f, -6.54f, -8.00f, -2.88f, -0.78f, -3.21f, -4.35f, -2.90f, -2.94f, -3.00f, -1.91f, -2.19f, -6.81f, -1.49f, -0.13f,
                                              -5.65f, -3.80f, -5.11f, -2.82f, -2.59f, 0.05f, -2.93f, -2.66f, -3.56f, -6.38f, -4.05f, -0.95f };
    return t;
}
} // namespace nb
