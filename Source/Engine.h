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

/** Smooth 8-line feedback delay network reverb: dense, dark tail without the metallic
    ringing of a comb-filter reverb. Low end is filtered out of the input so bass stays clean. */
struct HallReverb
{
    static constexpr int N = 8;
    std::vector<float> line[N];
    int pos[N] {}, len[N] {};
    float lp[N] {};
    std::vector<float> pre; int prePos = 0;
    float hpState = 0, sr = 44100, modPhase = 0;
    float gain[N] {}; float cachedSize = -1.0f;
    void prepare (double rate)
    {
        sr = (float) rate;
        static const float ms[N] { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f };
        for (int i = 0; i < N; ++i) { len[i] = (int) (ms[i] * 0.001f * sr * 1.6f); line[i].assign ((size_t) len[i] + 64, 0.0f); pos[i] = 0; lp[i] = 0; }
        pre.assign ((size_t) (0.03f * sr) + 1, 0.0f); prePos = 0;
    }
    void reset() { for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f); std::fill (pre.begin(), pre.end(), 0.0f); for (auto& x : lp) x = 0; hpState = 0; }
    /** size 0..1 -> decay, damp 0..1 */
    inline void process (float& l, float& r, float mix, float size)
    {
        float in = 0.5f * (l + r);
        hpState += (in - hpState) * (2.0f * 3.14159f * 180.0f / sr);   // remove lows from the reverb input
        in -= hpState;
        pre[(size_t) prePos] = in; if (++prePos >= (int) pre.size()) prePos = 0;
        in = pre[(size_t) prePos];

        if (size != cachedSize)
        {
            cachedSize = size;
            const float rt = 0.8f + size * 4.2f;                          // seconds
            for (int i = 0; i < N; ++i) gain[i] = std::pow (10.0f, -3.0f * (float) len[i] / (rt * sr));
        }
        modPhase += 0.3f / sr; if (modPhase >= 1.0f) modPhase -= 1.0f;
        const float mod = std::sin (6.2831853f * modPhase);
        float y[N];
        for (int i = 0; i < N; ++i)
        {
            float d = (float) len[i] - 1.0f - ((i & 1) ? mod : -mod) * 6.0f;
            float rp = (float) pos[i] - d; while (rp < 0) rp += (float) line[i].size();
            const int i0 = (int) rp; const float f = rp - (float) i0;
            const float* L = line[i].data(); const int sz = (int) line[i].size();
            const int i1 = i0 + 1 >= sz ? 0 : i0 + 1;
            y[i] = L[i0] + f * (L[i1] - L[i0]);
        }
        // Hadamard mix (fast Walsh-Hadamard, normalised)
        float h[N]; for (int i = 0; i < N; ++i) h[i] = y[i];
        for (int s = 1; s < N; s <<= 1)
            for (int i = 0; i < N; i += s * 2)
                for (int j = i; j < i + s; ++j) { const float a = h[j], b = h[j + s]; h[j] = a + b; h[j + s] = a - b; }
        const float norm = 0.35355339f;
        for (int i = 0; i < N; ++i)
        {
            float v = h[i] * norm * gain[i];
            lp[i] += (v - lp[i]) * 0.45f;                                   // damping: darker tail
            const float inj = (i < 4 ? in : -in) * 0.35f;
            line[i][(size_t) pos[i]] = lp[i] + inj;
            if (++pos[i] >= (int) line[i].size()) pos[i] = 0;
        }
        const float wl = (y[0] + y[2] + y[4] + y[6]) * 0.5f, wr = (y[1] + y[3] + y[5] + y[7]) * 0.5f;
        l = l * (1.0f - 0.3f * mix) + wl * mix;
        r = r * (1.0f - 0.3f * mix) + wr * mix;
    }
};

class Engine
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();

    /** Any block size is fine: blocks larger than prepared are split into safe chunks. */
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
    std::array<Voice, 16> voices;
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
    void processChunk (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Transport&,
                       const SoundParams&, const GenParams&, const Pattern* pattern, Role role);
    juce::AudioBuffer<float> scratch, delayBuf;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    int maxChunk = 512;
    juce::MidiBuffer chunkMidi;
    int delayWrite = 0;
    SVF delayLpL, delayLpR, delayHpL, delayHpR;
    juce::dsp::Chorus<float> chorus;
    VintageChorus vintage;
    HallReverb hall;
    float cleanL = 0, cleanR = 0; bool cleanLows = false;
    const void* fxPattern = nullptr; float fxDense = 0.5f;
    float crushHoldL = 0, crushHoldR = 0; int crushCounter = 0;
    juce::SmoothedValue<float> pumpGain { 1.0f };
    float gateGain = 1.0f;
    float throwEnv = 0.0f, throwAmount = 0.0f;
    float tapePhase = 0.0f;
};
} // namespace ns
