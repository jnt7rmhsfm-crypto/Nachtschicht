#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "Params.h"
#include "AnalogFilter.h"

namespace ns
{
/** Zero-delay-feedback state variable filter (Andrew Simper / Cytomic design). */
struct SVF
{
    float ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    struct Out { float lp, bp, hp; };
    inline Out process (float v0, float g, float k)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1, a3 = g * a2;
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return { v2, v1, v0 - k * v1 - v2 };
    }
};

inline float fastTanh (float x)
{
    x = juce::jlimit (-3.0f, 3.0f, x);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/** Transistor-ladder style low pass (4 one-pole stages with saturating feedback). */
struct Ladder
{
    float s[4] {};
    void reset() { for (auto& x : s) x = 0; }
    inline float process (float in, float G, float k, float drive, int poles)
    {
        float x = fastTanh (in * drive - k * s[poles - 1]);
        for (int i = 0; i < poles; ++i)
        {
            const float v = (x - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            x = y;
        }
        return x * (1.0f + k * 0.35f);
    }
};

struct ModState
{
    float lfo = 0, lfo2 = 0;     // -1..1, global LFOs
    float modWheel = 0;          // 0..1
    float arcCut = 0;            // octaves, from the 8-bar tension curve
};

class Voice
{
public:
    void prepare (double sampleRate);
    void start (int note, float velocity, bool accent, bool retrigger, float glideSeconds, const SoundParams&, int fx = 0);
    void release();
    void kill();
    bool isActive() const { return active; }
    bool isGateOn() const { return gate; }
    int  getNote() const { return note; }
    juce::uint64 age = 0;

    void render (float* left, float* right, int numSamples, const SoundParams&, const ModState&);

private:
    float oscSample (int wave, float phase, float dt, float pw, float shape, float fmIndex, int ratio) const;
    void updateEnvelopes (const SoundParams&);

    double sr = 44100.0;
    bool active = false, gate = false, accent = false;
    int note = 60;
    float velocity = 1.0f;

    float currentPitch = 60.0f, targetPitch = 60.0f, glideCoeff = 0.0f;

    static constexpr int maxUnison = 7;
    float ph1[maxUnison] {}, ph2[maxUnison] {};
    float subPhase = 0.0f;
    juce::Random noise;

    juce::ADSR ampEnv, filtEnv;
    SVF fL1, fL2, fR1, fR2;
    Ladder ladL, ladR;
    AnalogFilter filt;           // analog models (sst-filters), stereo in one SIMD call
    SVF formL[3], formR[3];
    int controlCounter = 0;
    float g = 0.5f, k = 1.0f, G = 0.5f, ladK = 0.0f;
    float fg[3] {};

    float uniSpread[maxUnison] {}, uniRatio[maxUnison] {}, dt1c[maxUnison] {}, dt2c[maxUnison] {};
    float osc2Ratio = 1.0f, subDt = 0.0f;

    // per control step modulation results
    float cShape = 0.3f, cFmIdx = 0.0f, cVolMod = 0.0f, cPan = 0.0f;

    // pitch envelope, drop effect, analog drift
    float pEnv = 0.0f, dropVal = 0.0f;
    bool  dropActive = false;
    float driftPitch = 0.0f, driftWalk = 0.0f, driftCut = 0.0f;
};
} // namespace ns
