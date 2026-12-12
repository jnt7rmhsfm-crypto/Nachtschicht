#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "Params.h"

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

struct ModState
{
    float lfo = 0;        // -1..1, global LFO value for this sample block
    int   lfoTarget = 0;
    float lfoDepth = 0;
};

class Voice
{
public:
    void prepare (double sampleRate);
    void start (int note, float velocity, bool accent, bool retrigger, float glideSeconds, const SoundParams&);
    void release();
    void kill();
    bool isActive() const { return active; }
    bool isGateOn() const { return gate; }
    int  getNote() const { return note; }
    juce::uint64 age = 0;

    /** Adds this voice into the stereo buffers. */
    void render (float* left, float* right, int numSamples, const SoundParams&, const ModState&);

private:
    float oscSample (int wave, float phase, float dt, float pw) const;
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
    SVF formL[3], formR[3];
    int controlCounter = 0;
    float g = 0.5f, k = 1.0f;
    float fg[3] {};
    float uniSpread[maxUnison] {}, uniRatio[maxUnison] {}, dt1c[maxUnison] {}, dt2c[maxUnison] {};
    float osc2Ratio = 1.0f, subDt = 0.0f;
    int pitchCounter = 0;
};
} // namespace ns
