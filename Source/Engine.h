#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Voice.h"
#include "Pattern.h"

namespace ns
{
struct Transport
{
    bool   playing = false;
    bool   forced = false;     // PLAY button in the plugin: runs without host / without trigger note
    double ppq = 0.0;
    double bpm = 124.0;
};

/** Stereo chorus in the style of classic 80s poly synths (two modulated delay taps). */
struct VintageChorus
{
    std::vector<float> buf;
    int pos = 0;
    float phase = 0, sr = 44100;
    void prepare (double rate) { sr = (float) rate; buf.assign (4096, 0.0f); pos = 0; }
    void reset() { std::fill (buf.begin(), buf.end(), 0.0f); }
    inline void process (float& l, float& r, float mix)
    {
        const int n = (int) buf.size();
        buf[(size_t) pos] = 0.5f * (l + r);
        phase += 0.55f / sr; if (phase >= 1.0f) phase -= 1.0f;
        const float tri = 4.0f * std::abs (phase - 0.5f) - 1.0f;
        auto tap = [&] (float ms)
        {
            float d = ms * 0.001f * sr;
            float rp = (float) pos - d; while (rp < 0) rp += (float) n;
            const int i0 = (int) rp; const float f = rp - (float) i0;
            return buf[(size_t) i0] + f * (buf[(size_t) ((i0 + 1) % n)] - buf[(size_t) i0]);
        };
        const float wl = tap (3.6f + 1.7f * tri), wr = tap (3.6f - 1.7f * tri);
        if (++pos >= n) pos = 0;
        l = l * (1.0f - 0.5f * mix) + wl * mix;
        r = r * (1.0f - 0.5f * mix) + wr * mix;
    }
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();

    void process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Transport&,
                  const SoundParams&, const GenParams&, const Pattern* pattern, Role role);

    std::atomic<int> currentStep { -1 };
    std::atomic<int> transpose { 0 };
    std::atomic<bool> waitingForNote { false };

private:
    struct Event { int offset; bool on; int note; float vel; bool accent; bool slide; int fx; };

    void noteOn (int note, float vel, bool accent, bool slide, int fx, const SoundParams&);
    void noteOff (int note, const SoundParams&);
    void allNotesOff();
    void addEvent (const Event&);
    void processFx (juce::AudioBuffer<float>&, const SoundParams&, const Transport&, double ppqStart, double ppqPerSample);

    double sr = 44100.0;
    std::array<Voice, 12> voices;
    std::vector<Event> events;
    juce::uint64 ageCounter = 0;
    std::vector<int> heldNotes;

    struct PendingOff { double ppq; int note; };
    std::vector<PendingOff> pendingOffs;
    bool seqWasRunning = false;
    double expectedPpq = -1.0;
    std::vector<int> triggerKeys;
    float modWheel = 0.0f;

    juce::Random rng;
    float shValue[2] {}; int lastShCycle[2] { -1, -1 };

    // fx
    juce::AudioBuffer<float> scratch, delayBuf;
    int delayWrite = 0;
    SVF delayLpL, delayLpR, delayHpL, delayHpR;
    juce::dsp::Chorus<float> chorus;
    VintageChorus vintage;
    juce::dsp::Reverb reverb;
    float crushHoldL = 0, crushHoldR = 0; int crushCounter = 0;
    juce::SmoothedValue<float> pumpGain { 1.0f };
    float gateGain = 1.0f;
    float throwEnv = 0.0f, throwAmount = 0.0f;
    float tapePhase = 0.0f;
};
} // namespace ns
