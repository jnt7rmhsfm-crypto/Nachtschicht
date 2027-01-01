#pragma once
#include <vector>
namespace nb
{
// Loudness match per preset in dB (measured offline with tools/render.cpp, target -15 dB RMS at Cutoff 50 %).
inline const std::vector<float>& presetTrims()
{
    static const std::vector<float> t {
        -1.10f, -2.50f, -0.02f, -1.49f, -3.04f, -5.44f, -3.43f, -3.27f, -2.88f, 0.85f, -3.92f, -4.11f,
        -2.08f, -1.37f, -3.82f, -3.70f, -4.23f, 0.12f, -1.16f, -0.99f, 0.29f, -3.81f, -1.61f, -2.64f,
        -2.02f, -1.86f, -1.37f, 0.66f, -1.67f, -2.18f, -2.66f, -1.97f, -0.95f, -2.76f, -1.39f, -3.71f,
        -0.73f, -6.54f, -8.00f, -2.88f, -0.78f, -3.21f, -4.35f, -2.90f, -2.94f, -3.00f, -1.91f, -2.19f,
        -6.81f, -1.49f, -0.13f, -5.65f, -3.80f, -5.11f, -2.82f, -2.59f, 0.05f, -2.93f, -2.66f, -3.56f,
        -6.38f, -4.05f, -0.95f };
    return t;
}
} // namespace nb
