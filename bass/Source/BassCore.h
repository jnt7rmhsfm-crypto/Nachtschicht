#pragma once
// NACHTBASS sound engine. Pure C++ (no JUCE), so the plugin and the offline
// test renderer share exactly the same code.
//
// Two layers:
//   Sub   - clean mono sine. The filter never touches it.
//   Biss  - the "catch": saw/square, drive, ladder low-pass (Surge XT model) with its
//           own decay envelope, high-passed so it never fights the sub.
// The Cutoff parameter is only ever read here, never written: FL automation owns it.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "AnalogFilter.h"
#include "BassLines.h"

namespace nb
{
constexpr float twoPi = 6.28318530718f;

struct Params
{
    // the five big knobs
    float sub = 0.8f, biss = 0.6f, cutoff = 0.5f, drive = 0.3f, pump = 0.5f;
    // expert
    float reso = 0.3f, fBase = 350.0f, fEnv = 0.5f, fDecay = 0.25f, velFilter = 0.5f, keyTrack = 0.3f;
    float aDecay = 0.6f, aSustain = 0.8f, aRelease = 0.03f;
    float glide = 0.06f, wave = 0.0f, detune = 0.15f, punch = 0.2f, drift = 0.3f, subWarm = 0.2f;
    int catchOct = 0, subOct = 0;
    // character (in the spirit of the classic analog bass families)
    int model = 0;             // 0 Moog, 1 Juno pulse, 2 MS-20 ring, 3 Sync, 4 FM, 5 Reese, 6 Orgel (drawbars)
    int filterType = 0;        // 0 Ladder, 1 Cascade, 2 Bite (Korg 35), 3 SEM (OB), 4 Bandpass, 5 Acid (diode), 6 Vokal (talking formants)
    float farbe = 0.3f;        // model colour: pulse width / ring / sync sweep / FM index / reese spread
    float pitchEnv = 0.0f;     // semitones at note start, decays (negative = rises into the note)
    float pitchDecay = 0.08f;  // seconds
    float chorus = 0.0f;       // chorus on the Biss layer only (sub stays mono)
    float dreck = 0.0f;
    float bissHp = 110.0f;
    int lfoRate = 0;           // 0 off, 1 = 1/4, 2 = 1/8, 3 = 1/8 triplet, 4 = 1/16, 5 = 1/2 (tempo synced)
    int lfoShape = 0;          // 0 sine, 1 saw down, 2 smooth square
    float lfoDepth = 0.0f;     // 0..1 = up to 4 octaves of filter movement     // high-pass on the Biss layer (lower = the dirt reaches down to the fundamental)        // dirt after the filter: asymmetric clipping, fold-back, bit and sample-rate crush
    float pumpLen = 0.45f;     // beats until the pump is fully back up
    float swing = 0.0f;
    float volumeDb = 0.0f;
    float trimDb = 0.0f;       // per preset loudness match (not a host parameter)
};

// ---------------------------------------------------------------------------
/** 2x -> 1x decimator: 47-tap windowed-sinc half-band FIR, polyphase. Every second tap of a
    half-band filter is zero except the centre one, and the rest is symmetric: 12 multiplies + 1. */
class HalfBand
{
public:
    static constexpr int taps = 47, half = 24;
    HalfBand()
    {
        const int c = taps / 2;
        std::array<double, taps> full {};
        double s = 0;
        for (int i = 0; i < taps; ++i)
        {
            const int n = i - c;
            const double sinc = n == 0 ? 0.5 : (n & 1) ? std::sin (M_PI * n * 0.5) / (M_PI * n) : 0.0;
            const double w = 0.42 - 0.5 * std::cos (2.0 * M_PI * i / (taps - 1)) + 0.08 * std::cos (4.0 * M_PI * i / (taps - 1));
            full[(size_t) i] = sinc * w; s += full[(size_t) i];
        }
        for (int j = 0; j < half / 2; ++j) h[(size_t) j] = (float) (full[(size_t) (2 * j)] / s);
        centre = (float) (full[(size_t) c] / s);
        reset();
    }
    void reset() { a.fill (0.0f); b.fill (0.0f); pos = 0; }
    inline float process (float first, float second)
    {
        // the odd phase runs through the FIR, the even phase is only a delay. Written twice: always contiguous.
        b[(size_t) pos] = b[(size_t) (pos + half)] = second;
        a[(size_t) pos] = a[(size_t) (pos + half)] = first;
        const float* lo = b.data() + pos + 1;               // oldest of the last 24
        const float* hi = lo + half - 1;                    // newest
        float acc[4] {};
        for (int j = 0; j < half / 2; j += 4)
            for (int k = 0; k < 4; ++k) acc[k] += h[(size_t) (j + k)] * (lo[j + k] + hi[-(j + k)]);
        const float out = acc[0] + acc[1] + acc[2] + acc[3] + centre * a[(size_t) (pos + half - 11)];
        if (++pos == half) pos = 0;
        return out;
    }
private:
    std::array<float, half / 2> h {};
    std::array<float, half * 2> a {}, b {};
    float centre = 0.5f;
    int pos = 0;
};

/** Simple TPT state-variable filter (used for the high-pass on the catch layer and the sub tidy-up). */
struct SVF
{
    float g = 0, k = 1.41421f, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    void set (float fc, float sr, float q = 0.7071f)
    {
        g = std::tan (3.14159265f * std::min (fc, sr * 0.45f) / sr); k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() { ic1 = ic2 = 0; }
    inline float bandpass (float v0)
    {
        const float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        return v1;
    }
    inline void tick (float v0, float& lp, float& hp)
    {
        const float v3 = v0 - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
        lp = v2; hp = v0 - k * v1 - v2;
    }
};

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

inline float fastTanh (float x)
{
    x = std::clamp (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

/** sin (2 pi phase) for phase in 0..1 (error below 2e-6, no library call). */
inline float fastSin (float phase)
{
    float x = phase - 0.5f;                                 // -0.5..0.5, sin (2 pi phase) = -sin (2 pi x)
    if (x > 0.25f) x = 0.5f - x; else if (x < -0.25f) x = -0.5f - x;
    const float y = x * twoPi, y2 = y * y;
    return -y * (1.0f + y2 * (-1.0f / 6.0f + y2 * (1.0f / 120.0f + y2 * (-1.0f / 5040.0f + y2 * (1.0f / 362880.0f - y2 / 39916800.0f)))));
}
inline float fastCos (float phase) { phase += 0.25f; return fastSin (phase >= 1.0f ? phase - 1.0f : phase); }

// ---------------------------------------------------------------------------
/** One monophonic bass voice: last note wins, legato notes glide, envelopes restart from
    their current level (no jumps), oscillator phases reset only from silence. */
class Voice
{
public:
    void prepare (float sampleRate)
    {
        sr = sampleRate;
        filt.prepare (sr * 2.0f, ctrlBlock * 2);     // coefficients glide over exactly one control block
        hp.reset(); subLp.reset(); dec.reset();
        lastNote = -1000.0f; filterSettled = 0; ctrl = 0; snapPitch = true;
        amp = fenv = 0; stage = Idle;
    }

    void noteOn (int id, float pitch, float vel, bool legato, const Params& p)
    {
        currentId = id;
        target = pitch;
        velocity = vel;
        const bool sounding = stage != Idle && amp > 1.0e-4f;
        if (legato && sounding && stage != Release)
        {
            glideActive = true;           // slide: pitch moves, envelopes keep going
            return;
        }
        glideActive = false;
        current = pitch;
        if (! sounding)
        {
            subPhase = 0.0f;              // start the sine at its zero crossing: no click
            ph1 = 0.0f; ph2 = 0.37f; ph3 = 0.71f;
            dec.reset();
        }
        stage = Attack;                   // envelopes restart from where they are
        fenvTarget = 1.0f;
        punchEnv = 1.0f;
        penv = 1.0f;
        ctrl = 0; snapPitch = true;       // new note: control values are refreshed at its first sample
        noteCutoffJitter = (rand01() - 0.5f) * p.drift * 0.35f;
    }

    void noteOff (int id)
    {
        if (id == currentId && stage != Idle) stage = Release;
    }

    void kill() { if (stage != Idle) stage = Release; }

    bool isActive() const { return stage != Idle; }

    /** Renders one sample: the sub and the Biss layer separately (the engine adds chorus to Biss only). */
    inline void render (const Params& p, float cutoffNorm, float& subOutput, float& catchOutput)
    {
        subOutput = catchOutput = 0.0f;
        if (stage == Idle) return;

        if (--ctrl < 0) { ctrl = ctrlBlock - 1; updateControl (p, cutoffNorm); }

        // --- envelopes (per sample, all exponential with short minimums: no clicks) ---
        const float atk = attackCoef;
        switch (stage)
        {
            case Attack:  amp += (1.25f - amp) * atk; if (amp >= 1.0f) { amp = 1.0f; stage = Decay; } break;
            case Decay:   amp += (p.aSustain - amp) * cDecay; break;
            case Release: amp += (0.0f - amp) * cRelease;
                          if (amp < 1.0e-5f) { amp = 0; stage = Idle; return; } break;
            default: break;
        }
        // filter env: 1.5 ms rise, then decays
        if (fenvTarget > 0.5f) { fenv += (1.05f - fenv) * cFilterAttack; if (fenv >= 1.0f) { fenv = 1.0f; fenvTarget = 0.0f; } }
        else fenv += (0.0f - fenv) * cFilterDecay;

        // --- sub: pure sine, filter never touches it (pitch is interpolated between control points) ---
        subInc += subIncStep; dt1 += dt1Step; dt2 += dt2Step;
        subPhase += subInc; if (subPhase >= 1.0f) subPhase -= 1.0f;
        float s = fastSin (subPhase);
        if (p.subWarm > 0.001f) { s = fastTanh (s * warmDrive) * warmNorm; }
        float sLp, sHp; subLp.tick (s, sLp, sHp);           // keep only the warm low part
        const float subOut = sLp * p.sub * (0.92f + 0.08f * velocity);

        // --- catch layer at 2x ---
        if (p.biss < 0.0005f) { subOutput = subOut * amp * 0.42f; return; }
        const float inv2 = 0.5f / sr;
        float o[2];
        for (int k = 0; k < 2; ++k)
        {
            float x = 0.0f;
            switch (p.model)
            {
                default:
                case 0:   // Moog: fat saw/square stack
                {
                    float a = osc (ph1, dt1, p.wave), b = osc (ph2, dt2, p.wave);
                    x = (a + b * p.detune * 0.9f) * 0.6f;
                    break;
                }
                case 1:   // Juno: one pulse, slow PWM (chorus comes after the filter)
                {
                    pwmPhase += 0.6f * inv2; if (pwmPhase >= 1.0f) pwmPhase -= 1.0f;
                    const float pw = std::clamp (0.5f - p.farbe * 0.42f + 0.06f * fastSin (pwmPhase) * p.farbe, 0.06f, 0.5f);
                    x = pulse (ph1, dt1, pw) * 0.75f + osc (ph2, dt2, 0.0f) * p.detune * 0.3f;
                    break;
                }
                case 2:   // MS-20: saw against a square, ring modulated: dirty, metallic
                {
                    const float a = osc (ph1, dt1, 0.0f);
                    const float b = pulse (ph2, dt2 * (1.0f + p.farbe * 0.5f), 0.5f);
                    x = (a * (1.0f - 0.6f * p.farbe) + a * b * p.farbe * 1.3f + b * 0.25f) * 0.7f;
                    break;
                }
                case 3:   // Sync: slave saw reset by the master, swept by the filter envelope
                {
                    const float ratio = 1.0f + p.farbe * 4.0f * (0.25f + 0.75f * fenv);
                    ph1 += dt1;
                    if (ph1 >= 1.0f) { ph1 -= 1.0f; ph2 = ph1 * ratio; }
                    else ph2 += dt1 * ratio;
                    while (ph2 >= 1.0f) ph2 -= 1.0f;
                    const float dts = dt1 * ratio;
                    x = (2.0f * ph2 - 1.0f - polyBlep (ph2, dts)) * 0.65f;
                    break;
                }
                case 4:   // FM: two-operator bass, index follows the filter envelope
                {
                    ph1 += dt1; if (ph1 >= 1.0f) ph1 -= 1.0f;
                    ph2 += dt1 * 2.0f; if (ph2 >= 1.0f) ph2 -= 1.0f;
                    const float index = p.farbe * 3.5f * (0.2f + 0.8f * fenv);
                    x = std::sin (twoPi * ph1 + index * fastSin (ph2)) * 0.8f;
                    break;
                }
                case 5:   // Reese: three detuned saws beating against each other
                {
                    const float d = 0.003f + p.farbe * 0.018f;
                    const float a = osc (ph1, dt1, p.wave), b = osc (ph2, dt1 * (1.0f + d), p.wave), c3 = osc (ph3, dt1 * (1.0f - d * 0.8f), p.wave);
                    x = (a + b + c3) * 0.38f;
                    break;
                }
                case 6:   // Orgel: house organ bass, additive drawbars (Farbe: 0 = round JD organ, 1 = M1-style with the 2 2/3' bar)
                {
                    // highest bar is the 12th harmonic (below 3 kHz): computed once per sample, interpolated to 2x
                    if (k == 0)
                    {
                        ph1 += dt1 * 2.0f; if (ph1 >= 1.0f) ph1 -= 1.0f;
                        organPrev = organ; organ = drawbars (ph1, p.farbe);
                    }
                    const float sum = k == 0 ? 0.5f * (organPrev + organ) : organ;
                    x = sum + osc (ph2, dt2, 0.0f) * p.detune * 0.15f;
                    break;
                }
            }
                        x = fastTanh (x * drv) * drvNorm;
            if (vowel) x = (form1.bandpass (x) * 1.4f + form2.bandpass (x) * 1.0f + form3.bandpass (x) * 0.5f) * 1.2f;
            else { float r = 0.0f; filt.process (x, r); }
            o[k] = x;
        }
        float c = dec.process (o[0], o[1]);
        if (p.bissHp != lastHp) { lastHp = p.bissHp; hp.set (p.bissHp, sr, 0.6f); }
        float cLp, cHp; hp.tick (c, cLp, cHp);
        c = fastTanh (cHp * (1.0f + p.drive * 1.5f)) * 0.85f;   // post saturation, gives it bite
        if (p.dreck > 0.001f)
        {
            // asymmetric hard drive (even + odd harmonics) and a little fold-back
            const float g = 1.0f + p.dreck * 9.0f;
            float y = c * g;
            y = y + 0.35f * p.dreck * y * y;
            if (y > 1.0f) y = 2.0f - y; else if (y < -1.0f) y = -2.0f - y;     // fold
            y = std::clamp (y, -1.0f, 1.0f);
            // crush: hold samples and reduce bits
            const float holdLen = 1.0f + p.dreck * p.dreck * 5.0f;
            if ((crushCount += 1.0f) >= holdLen) { crushCount -= holdLen; crushHold = std::floor (y * crushQ + 0.5f) / crushQ; }
            const float wet = std::min (1.0f, p.dreck * 1.4f);
            c = c * (1.0f - wet) + (0.75f * y + 0.25f * crushHold) * wet * 0.8f;
            float dl, dh; dirtLp.tick (c, dl, dh); c = dl;                    // tame the fizz above ~7 kHz
        }
        const float catchOut = c * p.biss * 3.4f * (0.7f + 0.3f * velocity);

        subOutput = subOut * amp * 0.42f;           // headroom: nothing clips at default settings
        catchOutput = catchOut * amp * 0.42f;
    }

    void setRateDependent()
    {
        hp.set (110.0f, sr, 0.6f);
        subLp.set (260.0f, sr, 0.7071f);
        dirtLp.set (7000.0f, sr, 0.7071f);
        punchCoef = std::exp (-(float) ctrlBlock / (0.018f * sr));
        cFilterAttack = coef (0.0015f);
        attackCoef = coef (0.0025f);
    }

    float currentPitch() const { return current; }

private:
    enum Stage { Idle, Attack, Decay, Release };

    inline float coef (float seconds) const { return 1.0f - std::exp (-1.0f / (std::max (seconds, 0.0005f) * sr)); }
    static inline float mtof (float m) { return 440.0f * std::exp2 ((m - 69.0f) / 12.0f); }
    inline float rand01() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.0f; }

    static inline float osc (float& ph, float dt, float wave)
    {
        ph += dt; if (ph >= 1.0f) ph -= 1.0f;
        const float saw = 2.0f * ph - 1.0f - polyBlep (ph, dt);
        if (wave < 0.001f) return saw;
        float ph2 = ph + 0.5f; if (ph2 >= 1.0f) ph2 -= 1.0f;
        const float saw2 = 2.0f * ph2 - 1.0f - polyBlep (ph2, dt);
        const float sq = saw - saw2;
        return saw * (1.0f - wave) + sq * wave * 0.8f;
    }

    static inline float pulse (float& ph, float dt, float pw)
    {
        ph += dt; if (ph >= 1.0f) ph -= 1.0f;
        float ph2 = ph + pw; if (ph2 >= 1.0f) ph2 -= 1.0f;
        const float a = 2.0f * ph - 1.0f - polyBlep (ph, dt);
        const float b = 2.0f * ph2 - 1.0f - polyBlep (ph2, dt);
        return (a - b) + (2.0f * pw - 1.0f) * 0.0f;
    }

    /** Sum of the organ's drawbars. sin (h x) comes from Chebyshev polynomials: one sin and cos for all bars. */
    inline float drawbars (float phase, float farbe)
    {
        if (farbe != lastFarbe)
        {
            lastFarbe = farbe;
            static constexpr float wa[] { 1.0f, 1.1f, 0.9f, 0.02f, 0.0f, 1.0f, 0.0f, 0.12f };
            static constexpr float wb[] { 1.0f, 0.4f, 0.4f, 0.28f, 0.16f, 0.9f, 0.06f, 0.0f };
            const float f = std::clamp (farbe, 0.0f, 1.0f);
            float norm = 0.0f;
            for (int j = 0; j < 8; ++j) { bar[j] = wa[j] + (wb[j] - wa[j]) * f; norm += bar[j]; }
            for (auto& b : bar) b *= 1.6f / norm;
        }
        const float s1 = fastSin (phase), c1 = fastCos (phase);
        const float s2 = 2.0f * s1 * c1, c2 = 1.0f - 2.0f * s1 * s1;
        const float s4 = 2.0f * s2 * c2, c4 = 1.0f - 2.0f * s2 * s2;
        const float s3 = s2 * c1 + c2 * s1, c3 = c2 * c1 - s2 * s1;
        const float s6 = 2.0f * s3 * c3, c6 = 1.0f - 2.0f * s3 * s3;
        return bar[0] * s1 + bar[1] * s2 + bar[2] * s3 + bar[3] * s4 + bar[4] * (s4 * c1 + c4 * s1)
             + bar[5] * s6 + bar[6] * 2.0f * s4 * c4 + bar[7] * 2.0f * s6 * c6;
    }

    /** Everything slow (pitch, filter cutoff, envelope coefficients) runs once per control block (8 samples). */
    void updateControl (const Params& p, float cutoffNorm)
    {
        cDecay = cached (kDecay, p.aDecay * 0.3f);
        cRelease = cached (kRelease, std::max (p.aRelease, 0.006f) * 0.3f);
        cFilterDecay = cached (kFilterDecay, p.fDecay * 0.3f);
        if (p.pitchDecay != lastPitchDecay) { lastPitchDecay = p.pitchDecay; penvCoef = std::exp (-(float) ctrlBlock / (std::max (p.pitchDecay, 0.005f) * sr)); }
        if (p.drive != lastDrive) { lastDrive = p.drive; drv = 1.0f + p.drive * 5.0f; drvNorm = 1.4f / std::sqrt (drv); }
        if (p.subWarm != lastWarm) { lastWarm = p.subWarm; warmDrive = 1.0f + p.subWarm * 2.5f; warmNorm = 1.0f / fastTanh (warmDrive); }
        if (p.dreck != lastDreck) { lastDreck = p.dreck; crushQ = std::exp2 (14.0f - p.dreck * 9.0f); }

        // pitch now (only right after a note start) and at the end of this block; linear in between
        driftState += ((rand01() - 0.5f) * 0.7071f - driftState) * 0.0004f;
        if (snapPitch) { current = glideActive ? current : target; pitchPoint (p, subInc, dt1, dt2); snapPitch = false; }
        punchEnv *= punchCoef; penv *= penvCoef;
        if (punchEnv < 1.0e-5f) punchEnv = 0.0f;
        if (penv < 1.0e-5f) penv = 0.0f;
        if (glideActive)
        {
            const float g = cached (kGlide, std::max (p.glide, 0.005f) * 0.3f / (float) ctrlBlock);
            current += (target - current) * g;
            if (std::abs (target - current) < 0.001f) { current = target; glideActive = false; }
        }
        else current = target;
        float subEnd, dt1End, dt2End;
        pitchPoint (p, subEnd, dt1End, dt2End);
        const float inv = 1.0f / (float) ctrlBlock;
        subIncStep = (subEnd - subInc) * inv; dt1Step = (dt1End - dt1) * inv; dt2Step = (dt2End - dt2) * inv;

        if (p.biss >= 0.0005f) updateFilter (p, cutoffNorm);
    }

    void pitchPoint (const Params& p, float& subI, float& d1, float& d2) const
    {
        const float pm = p.pitchEnv * penv;
        subI = mtof (current + 12.0f * (float) p.subOct + p.punch * 12.0f * punchEnv + pm) / sr;
        const float c = current + 12.0f * (float) p.catchOct + driftState * p.drift * 0.12f + pm;
        d1 = mtof (c) * 0.5f / sr;
        d2 = d1 * std::exp2 ((p.detune * 0.18f + driftState * p.drift * 0.05f) / 12.0f);
    }

    /** One-pole coefficient for a time constant; the exponential is only computed when the time changes. */
    enum { kDecay, kRelease, kFilterDecay, kGlide, numCached };
    float cached (int slot, float seconds)
    {
        if (cacheKey[slot] != seconds) { cacheKey[slot] = seconds; cacheVal[slot] = 1.0f - std::exp (-1.0f / (std::max (seconds, 1.0e-4f) * sr)); }
        return cacheVal[slot];
    }

    void updateFilter (const Params& p, float cutoffNorm)
    {
        float oct = (cutoffNorm - 0.5f) * 8.0f;                              // Cutoff: +-4 octaves around the preset's base
        oct += p.fEnv * 5.0f * fenv * (0.55f + 0.45f * velocity);          // decay envelope
        oct += p.velFilter * 2.0f * (velocity - 0.75f);                    // accents open the filter
        oct += p.keyTrack * (current - 36.0f) / 12.0f;
        oct += noteCutoffJitter;
        oct += p.lfoDepth * 4.0f * lfo;                                    // tempo-synced movement
        const float hz = std::clamp (p.fBase * 1.7f * std::exp2 (oct), 25.0f, 18000.0f);
        vowel = p.filterType == 6;
        if (vowel)
        {
            // morph u - o - a - e - i with the cutoff (formant frequencies of a male voice)
            static constexpr float F1[] { 300, 450, 750, 500, 300 }, F2[] { 870, 800, 1250, 1750, 2200 }, F3[] { 2240, 2830, 2600, 2500, 2900 };
            const float t = std::clamp (std::log2 (hz / 120.0f) / 6.0f, 0.0f, 0.999f) * 4.0f;
            const int i = (int) t; const float f = t - (float) i;
            auto lerp = [&] (const float* a) { return a[i] + (a[i + 1] - a[i]) * f; };
            const float q = 3.0f + p.reso * 9.0f;
            form1.set (lerp (F1), sr * 2.0f, q); form2.set (lerp (F2), sr * 2.0f, q); form3.set (lerp (F3), sr * 2.0f, q * 1.5f);
            return;
        }
        static constexpr int types[] { 4, 7, 8, 6, 2, 5 };   // Ladder, Cascade (clean LP24), Bite (Korg 35), SEM (OB), Bandpass, Acid (diode)
        // a settled filter keeps its coefficients: no need to compute the same ones again
        const float note = std::log2 (hz) * 12.0f;
        const bool same = std::abs (note - lastNote) < 0.004f && p.reso == lastReso && p.filterType == lastType;
        if (same) { if (++filterSettled > 2) return; }
        else { filterSettled = 0; lastNote = note; lastReso = p.reso; lastType = p.filterType; }
        filt.setParams (types[std::clamp (p.filterType, 0, 5)], hz, p.reso * 0.92f);
    }

    float sr = 44100.0f;
    ns::AnalogFilter filt;
    HalfBand dec;
    SVF hp, subLp, dirtLp, form1, form2, form3;
    bool vowel = false;
public:
    float lfo = 0.0f;          // set by the engine each sample (-1..1, tempo synced)
private:
    float crushCount = 0, crushHold = 0, lastHp = 110.0f;
    Stage stage = Idle;
    float amp = 0, fenv = 0, fenvTarget = 0, punchEnv = 0, punchCoef = 0.99f, attackCoef = 0.01f;
    float current = 36, target = 36, velocity = 0.8f;
    bool glideActive = false;
    float subPhase = 0, ph1 = 0, ph2 = 0.37f, ph3 = 0.71f, pwmPhase = 0, penv = 0, penvCoef = 0.999f, driftState = 0, noteCutoffJitter = 0;
    static constexpr int ctrlBlock = 8;
    float organ = 0, organPrev = 0, lastFarbe = -1, bar[8] {};
    int ctrl = 0, currentId = -1;
    bool snapPitch = true;
    float subInc = 0, dt1 = 0, dt2 = 0, subIncStep = 0, dt1Step = 0, dt2Step = 0;
    float cDecay = 0, cRelease = 0, cFilterAttack = 0, cFilterDecay = 0;
    float cacheKey[numCached] { -1, -1, -1, -1 }, cacheVal[numCached] {};
    float lastPitchDecay = -1, lastDrive = -1, lastWarm = -1, lastDreck = -1, drv = 1, drvNorm = 1, warmDrive = 1, warmNorm = 1, crushQ = 16384;
    float lastNote = -1000, lastReso = -1; int lastType = -1, filterSettled = 0;
    uint32_t seed = 12345u;
};

// ---------------------------------------------------------------------------
struct MidiEvent { int offset; bool on; int note; float velocity; };

struct Transport
{
    bool running = false;      // the host is playing
    double ppq = 0.0;          // clock at the first sample of the block: host-synced while it plays, free-running otherwise
    double bpm = 125.0;
};

enum class Mode { Pattern = 0, Midi = 1 };
enum class Start { Note = 0, Transport = 1 };

/** Small stereo chorus for the Biss layer (two modulated taps, Juno style). */
struct Chorus
{
    std::array<float, 4096> buf {};
    int pos = 0; float phase = 0;
    inline void process (float in, float& l, float& r, float mix, float sr)
    {
        buf[(size_t) pos] = in;
        phase += 0.5f / sr; if (phase >= 1.0f) phase -= 1.0f;
        const float tri = 4.0f * std::abs (phase - 0.5f) - 1.0f;
        auto tap = [&] (float ms)
        {
            float rp = (float) pos - ms * 0.001f * sr; while (rp < 0) rp += 4096.0f;
            const int i0 = (int) rp; const float f = rp - (float) i0;
            return buf[(size_t) i0] + f * (buf[(size_t) ((i0 + 1) & 4095)] - buf[(size_t) i0]);
        };
        const float wl = tap (6.0f + 2.0f * tri), wr = tap (6.0f - 2.0f * tri);
        pos = (pos + 1) & 4095;
        l = in * (1.0f - 0.4f * mix) + wl * mix * 0.8f;
        r = in * (1.0f - 0.4f * mix) + wr * mix * 0.8f;
    }
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        voice.prepare (sr);
        voice.setRateDependent();
        pumpGain = 1.0f; dcX = dcY = 0;
        heldMidi.clear(); triggers.clear();
        pending.clear();
        cutoffSmooth = -1.0f;
        cutoffCoef = 1.0f - std::exp (-1.0f / (0.012f * sr));      // 12 ms: automation stays smooth
        pumpCoef = 1.0f - std::exp (-1.0f / (0.0025f * sr));
        silentFor = chorusTail; nextEvent = -1.0e9;
    }

    /** The pattern must outlive the engine (all lines are built once at start-up). */
    void setPattern (const Pattern* p) { pattern = p; }

    /** key = pitch class of the root (0 = C). */
    void process (float* outL, float* outR, int numSamples, const Params& p, const Transport& tr,
                  const std::vector<MidiEvent>& midi, Mode mode, Start start, int key, int octave, bool preview)
    {
        const double ppqPerSample = tr.bpm / 60.0 / sr;
        if (cutoffSmooth < 0) cutoffSmooth = p.cutoff;
        if (p.volumeDb + p.trimDb != gainDb) { gainDb = p.volumeDb + p.trimDb; outGain = std::pow (10.0f, gainDb / 20.0f); }
        const float pumpInv = 1.0f / std::max (p.pumpLen, 0.05f);
        nextEvent = -1.0e9;                      // swing, line or tempo may have changed: look again

        // ---- pattern events for this block ----
        if (mode != lastMode) { voice.kill(); pending.clear(); triggers.clear(); heldMidi.clear(); lastMode = mode; }

        size_t mi = 0;
        for (int i = 0; i < numSamples; ++i)
        {
            // incoming MIDI at this sample
            while (mi < midi.size() && midi[mi].offset <= i)
            {
                const auto& e = midi[mi++];
                if (mode == Mode::Midi) handleMidiPlay (e, p, octave);
                else handleTrigger (e);
            }

            const double ppq = tr.ppq + i * ppqPerSample;

            if (mode == Mode::Pattern)
            {
                if (gateGrace > 0) --gateGrace;
                const bool seqGate = preview || (start == Start::Transport ? tr.running : (! triggers.empty() || gateGrace > 0));
                const bool jumped = std::abs (ppq - expectedPpq) > 0.01;
                if (seqGate && (! seqWasOn || jumped))
                {
                    if (jumped && seqWasOn) { voice.kill(); pending.clear(); }
                    lastStepDone = (int64_t) std::floor (ppq * 4.0 - 1.0e-6);
                }
                if (! seqGate && seqWasOn) { voice.kill(); pending.clear(); }
                seqWasOn = seqGate;
                if (! triggers.empty()) lastTrigger = triggers.back();
                if (seqGate)
                {
                    const int transpose = start == Start::Note ? ((lastTrigger % 12) - 9 + 12) % 12 : 0;
                    if (ppq >= nextEvent || jumped) stepSequencer (ppq, p, (key + transpose) % 12);
                }
            }
            else seqWasOn = false;
            expectedPpq = ppq + ppqPerSample;

            // ---- audio ----
            cutoffSmooth += (p.cutoff - cutoffSmooth) * cutoffCoef;
            if (voice.isActive()) silentFor = 0;
            else if (silentFor >= chorusTail)    // nothing sounds and the chorus has run out: no work at all
            {
                outL[i] = outR[i] = 0.0f; dcX = dcY = 0.0f; wasSilent = true;
                continue;
            }
            else ++silentFor;
            if (p.lfoRate > 0 && p.lfoDepth > 0.0f)
            {
                static constexpr double beatsPerCycle[] { 1.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 2.0 };
                const double cyc = ppq / beatsPerCycle[std::clamp (p.lfoRate, 0, 5)];
                const float ph = (float) (cyc - std::floor (cyc));
                float v = p.lfoShape == 1 ? 1.0f - 2.0f * ph
                        : p.lfoShape == 2 ? fastTanh (std::sin (twoPi * ph) * 4.0f)
                        : std::sin (twoPi * ph);
                voice.lfo = v;
            }
            else voice.lfo = 0.0f;
            float subS, catchS;
            voice.render (p, cutoffSmooth, subS, catchS);
            float cl = catchS, cr = catchS;
            if (p.chorus > 0.001f) chorus.process (catchS, cl, cr, p.chorus, sr);
            float x = subS + 0.5f * (cl + cr);
            const float side = 0.5f * (cl - cr);

            // tempo-synced pump (runs on the song grid, or free when nothing plays)
            const double beatPos = ppq;
            const float ph = (float) (beatPos - std::floor (beatPos));
            float target = 1.0f;
            if (p.pump > 0.001f)
            {
                const float t = std::min (ph * pumpInv, 1.0f);
                const float shape = 1.0f - t * t * (3.0f - 2.0f * t);       // smoothstep back up
                target = 1.0f - p.pump * 0.92f * shape;
            }
            if (wasSilent) { pumpGain = target; wasSilent = false; }
            pumpGain += (target - pumpGain) * pumpCoef;
            x *= pumpGain;

            // DC block + gain + gentle safety clip
            const float y = x - dcX + 0.9995f * dcY; dcX = x; dcY = y;
            auto clip = [] (float o) { return std::abs (o) > 0.8f ? (o > 0 ? 1.0f : -1.0f) * (0.8f + 0.2f * fastTanh ((std::abs (o) - 0.8f) * 5.0f)) : o; };
            const float m = y * outGain, sd = side * pumpGain * outGain;
            outL[i] = clip (m + sd); outR[i] = clip (m - sd);   // sub mono; only a chorused Biss gets width
        }
        currentStep = seqWasOn ? (int) (lastStepDone % Pattern::steps + Pattern::steps) % Pattern::steps : -1;
    }

    int currentStep = -1;

private:
    struct Pending { double offPpq; int id; };

    void handleMidiPlay (const MidiEvent& e, const Params& p, int octave)
    {
        const int n = e.note + octave * 12;
        if (e.on)
        {
            const bool legato = ! heldMidi.empty() && p.glide > 0.0f;
            heldMidi.erase (std::remove (heldMidi.begin(), heldMidi.end(), n), heldMidi.end());
            heldMidi.push_back (n);
            voice.noteOn (n, (float) n, e.velocity, legato, p);
        }
        else
        {
            const bool wasTop = ! heldMidi.empty() && heldMidi.back() == n;
            heldMidi.erase (std::remove (heldMidi.begin(), heldMidi.end(), n), heldMidi.end());
            if (wasTop && ! heldMidi.empty())
                voice.noteOn (heldMidi.back(), (float) heldMidi.back(), e.velocity > 0 ? e.velocity : 0.8f, true, p);   // fall back, legato
            else if (wasTop)
                voice.noteOff (n);
        }
    }

    void handleTrigger (const MidiEvent& e)
    {
        if (e.on)
        {
            triggers.erase (std::remove (triggers.begin(), triggers.end(), e.note), triggers.end());
            triggers.push_back (e.note);
            gateGrace = 0;
        }
        else
        {
            triggers.erase (std::remove (triggers.begin(), triggers.end(), e.note), triggers.end());
            if (triggers.empty()) gateGrace = (int) (0.004f * sr);   // FL re-triggers looped notes: bridge the gap
        }
    }

    double stepOnset (int64_t k, const Params& p) const
    {
        return (double) k / 4.0 + ((k & 1) ? p.swing * 0.125 : 0.0);
    }

    void stepSequencer (double ppq, const Params& p, int rootPc)
    {
        // note offs due
        for (size_t j = 0; j < pending.size();)
        {
            if (ppq >= pending[j].offPpq) { voice.noteOff (pending[j].id); pending.erase (pending.begin() + (long) j); }
            else ++j;
        }
        // next step onset reached?
        const int64_t next = lastStepDone + 1;
        if (ppq < stepOnset (next, p)) { scheduleNext (p); return; }
        lastStepDone = next;
        nextEvent = -1.0e9;                      // look again at the next sample

        const int step = (int) (((next % Pattern::steps) + Pattern::steps) % Pattern::steps);
        if (pattern == nullptr) return;
        const Note* n = pattern->at (step);
        if (n == nullptr) return;

        const int pitch = pattern->pitchFor (rootPc, n->semi);
        const bool legato = prevSlide && voice.isActive();
        const int id = ++noteCounter;
        voice.noteOn (id, (float) pitch, n->velocity, legato, p);
        pending.push_back ({ stepOnset (next, p) + pattern->gateBeats (*n), id });
        prevSlide = n->slide;
    }

    /** Nothing happens before this time, so the sequencer sleeps until then. */
    void scheduleNext (const Params& p)
    {
        nextEvent = stepOnset (lastStepDone + 1, p);
        for (auto& e : pending) nextEvent = std::min (nextEvent, e.offPpq);
    }

    static constexpr int chorusTail = 4096;
    float cutoffCoef = 0.002f, pumpCoef = 0.01f, gainDb = -1000.0f, outGain = 1.0f;
    int silentFor = chorusTail; bool wasSilent = true;
    double nextEvent = -1.0e9;

    float sr = 44100.0f;
    Voice voice;
    Chorus chorus;
    const Pattern* pattern = nullptr;
    std::vector<int> heldMidi, triggers;
    std::vector<Pending> pending;
    Mode lastMode = Mode::Pattern;
    bool seqWasOn = false, prevSlide = false;
    int64_t lastStepDone = -1;
    int noteCounter = 1000, gateGrace = 0;
    float pumpGain = 1.0f, dcX = 0, dcY = 0, cutoffSmooth = -1.0f;
    double expectedPpq = -1.0;
    int lastTrigger = 57;
};
} // namespace nb
