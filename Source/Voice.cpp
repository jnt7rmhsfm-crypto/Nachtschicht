#include "Voice.h"

namespace ns
{
static inline float polyBlep (float t, float dt)
{
    if (t < dt)        { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

static inline float sawBlep (float t, float dt) { return 2.0f * t - 1.0f - polyBlep (t, dt); }

// Lookup tables are much cheaper than std::sin per sample
namespace
{
constexpr int tableSize = 4096;
struct Tables
{
    float sine[tableSize + 1], organ[tableSize + 1];
    Tables()
    {
        static const float harm[] { 1, 2, 3, 4, 6, 8 };
        static const float amp[]  { 1.0f, 0.65f, 0.45f, 0.35f, 0.2f, 0.15f };
        for (int i = 0; i <= tableSize; ++i)
        {
            const double ph = juce::MathConstants<double>::twoPi * i / tableSize;
            sine[i] = (float) std::sin (ph);
            double o = 0; for (int k = 0; k < 6; ++k) o += amp[k] * std::sin (ph * harm[k]);
            organ[i] = (float) (o * 0.45);
        }
    }
};
const Tables& tables() { static const Tables t; return t; }

inline float lookup (const float* t, float phase)
{
    const float x = phase * tableSize;
    const int i = (int) x;
    const float f = x - (float) i;
    return t[i] + f * (t[i + 1] - t[i]);
}
} // namespace

static inline float fastTanh (float x)
{
    x = juce::jlimit (-3.0f, 3.0f, x);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

void Voice::prepare (double sampleRate)
{
    sr = sampleRate;
    ampEnv.setSampleRate (sampleRate);
    filtEnv.setSampleRate (sampleRate);
    kill();
}

void Voice::updateEnvelopes (const SoundParams& p)
{
    ampEnv.setParameters ({ p.aA, p.aD, p.aS, p.aR });
    filtEnv.setParameters ({ p.fA, p.fD, p.fS, p.fR });
}

void Voice::start (int n, float vel, bool acc, bool retrigger, float glideSeconds, const SoundParams& p)
{
    note = n;
    velocity = vel;
    accent = acc;
    targetPitch = (float) n;
    updateEnvelopes (p);

    if (! active || glideSeconds <= 0.0001f)
        currentPitch = targetPitch;

    glideCoeff = glideSeconds > 0.0001f ? (float) std::exp (-1.0 / (glideSeconds * 0.35 * sr)) : 0.0f;

    if (! active)
    {
        // spread unison start phases so the stack sounds wide immediately
        for (int i = 0; i < maxUnison; ++i) { ph1[i] = noise.nextFloat(); ph2[i] = noise.nextFloat(); }
        subPhase = 0.0f;
        fL1.reset(); fL2.reset(); fR1.reset(); fR2.reset();
        for (auto& f : formL) f.reset();
        for (auto& f : formR) f.reset();
    }

    if (retrigger || ! active)
    {
        ampEnv.noteOn();
        filtEnv.noteOn();
    }
    active = gate = true;
}

void Voice::release()
{
    gate = false;
    ampEnv.noteOff();
    filtEnv.noteOff();
}

void Voice::kill()
{
    active = gate = false;
    ampEnv.reset();
    filtEnv.reset();
}

float Voice::oscSample (int wave, float t, float dt, float pw) const
{
    switch (wave)
    {
        case 0: return sawBlep (t, dt);
        case 1: { float s = t < 0.5f ? 1.0f : -1.0f; s += polyBlep (t, dt); float t2 = t + 0.5f; if (t2 >= 1.0f) t2 -= 1.0f; s -= polyBlep (t2, dt); return s; }
        case 2: { float s = t < pw ? 1.0f : -1.0f; s += polyBlep (t, dt); float t2 = t + (1.0f - pw); if (t2 >= 1.0f) t2 -= 1.0f; s -= polyBlep (t2, dt); return s; }
        case 3: return 4.0f * std::abs (t - 0.5f) - 1.0f;
        case 4: return lookup (tables().sine, t);
        case 5:
        {   // drawbar organ (16' 8' 5 1/3' 4' 2 2/3' 2'); tame the top end for high notes
            const float o = lookup (tables().organ, t);
            return dt < 0.05f ? o : o * 0.7f + 0.3f * lookup (tables().sine, t);
        }
        case 6:
        {   // hoover-ish: saw plus octave saw
            float t2 = std::fmod (t * 2.0f, 1.0f);
            return 0.6f * sawBlep (t, dt) + 0.4f * sawBlep (t2, juce::jmin (0.5f, dt * 2.0f));
        }
    }
    return 0.0f;
}

void Voice::render (float* left, float* right, int numSamples, const SoundParams& p, const ModState& mod)
{
    if (! active) return;
    updateEnvelopes (p);

    const int uni = juce::jlimit (1, maxUnison, p.unison);
    osc2Ratio = std::exp2 ((p.osc2Semi + p.osc2Detune / 100.0f) / 12.0f);
    for (int u = 0; u < uni; ++u)
    {
        uniSpread[u] = uni == 1 ? 0.0f : (2.0f * (float) u / (float) (uni - 1) - 1.0f);
        uniRatio[u] = std::exp2 (uniSpread[u] * p.uniDetune * 0.5f / 12.0f);   // up to +-50 cents
    }
    pitchCounter = 0;
    const float uniNorm = 1.0f / std::sqrt ((float) uni);
    const float osc1Gain = 1.0f - p.oscMix, osc2Gain = p.oscMix;
    const float velGain = (1.0f - p.velSens) + p.velSens * velocity;
    const float accGain = accent ? 1.0f + p.accent * 0.45f : 1.0f;
    const float accEnv  = accent ? 1.0f + p.accent : 1.0f;
    const float nyq = (float) sr * 0.5f;

    // LFO routing
    float lfoCut = 0, lfoPitch = 0, lfoVol = 0, lfoPan = 0, lfoVowel = 0;
    switch (mod.lfoTarget)
    {
        case 0: lfoCut   = mod.lfo * mod.lfoDepth * 3.0f; break;           // +-3 octaves
        case 1: lfoPitch = mod.lfo * mod.lfoDepth * 1.0f; break;           // +-1 semitone
        case 2: lfoVol   = (mod.lfo * 0.5f + 0.5f) * mod.lfoDepth; break;
        case 3: lfoPan   = mod.lfo * mod.lfoDepth; break;
        case 4: lfoVowel = mod.lfo * mod.lfoDepth * 0.5f; break;
    }

    // formant frequencies for A E I O U
    static const float F[5][3] { { 800, 1150, 2900 }, { 400, 1600, 2700 }, { 350, 2300, 3000 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
    const float vow = juce::jlimit (0.0f, 1.0f, p.vowel + lfoVowel) * 3.999f;
    const int vi = (int) vow; const float vf = vow - (float) vi;

    for (int i = 0; i < numSamples; ++i)
    {
        // glide
        if (glideCoeff > 0.0f) currentPitch = targetPitch + (currentPitch - targetPitch) * glideCoeff;
        else currentPitch = targetPitch;

        const float fenv = filtEnv.getNextSample();
        const float aenv = ampEnv.getNextSample();
        if (! ampEnv.isActive()) { active = gate = false; return; }

        if (controlCounter-- <= 0)
        {
            controlCounter = 8;
            float octs = p.envAmt * fenv * 6.0f * accEnv + p.keyTrack * (currentPitch - 60.0f) / 12.0f + lfoCut;
            float fc = juce::jlimit (20.0f, nyq * 0.92f, p.cutoff * std::exp2 (octs));
            g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
            const float q = 0.5f + p.reso * p.reso * 18.0f;
            k = 1.0f / q;
            if (p.formant > 0.0f)
                for (int b = 0; b < 3; ++b)
                {
                    const float ff = F[vi][b] + (F[juce::jmin (vi + 1, 4)][b] - F[vi][b]) * vf;
                    fg[b] = std::tan (juce::MathConstants<float>::pi * juce::jmin (ff, nyq * 0.9f) / (float) sr);
                }
        }

        if (pitchCounter-- <= 0)
        {
            pitchCounter = 8;
            const float pitch = currentPitch + lfoPitch;
            const float baseFreq = 440.0f * std::exp2 ((pitch - 69.0f) / 12.0f);
            const float freq2 = baseFreq * osc2Ratio;
            for (int u = 0; u < uni; ++u)
            {
                dt1c[u] = juce::jmin (0.49f, baseFreq * uniRatio[u] / (float) sr);
                dt2c[u] = juce::jmin (0.49f, freq2 * uniRatio[u] / (float) sr);
            }
            subDt = baseFreq * 0.5f / (float) sr;
        }

        float l = 0, r = 0;
        for (int u = 0; u < uni; ++u)
        {
            const float dt1 = dt1c[u], dt2 = dt2c[u];

            const float s = osc1Gain * oscSample (p.osc1Wave, ph1[u], dt1, p.pulseWidth)
                          + osc2Gain * oscSample (p.osc2Wave, ph2[u], dt2, p.pulseWidth);
            ph1[u] += dt1; if (ph1[u] >= 1.0f) ph1[u] -= 1.0f;
            ph2[u] += dt2; if (ph2[u] >= 1.0f) ph2[u] -= 1.0f;

            const float pan = uniSpread[u] * p.uniWidth;
            l += s * (1.0f - juce::jmax (0.0f, pan));
            r += s * (1.0f + juce::jmin (0.0f, pan));
        }
        l *= uniNorm; r *= uniNorm;

        // sub + noise (mono)
        float sub = 0.0f;
        if (p.subLevel > 0.001f)
        {
            sub = lookup (tables().sine, subPhase) * p.subLevel;
            subPhase += subDt; if (subPhase >= 1.0f) subPhase -= 1.0f;
        }
        const float nz = p.noiseLevel > 0.001f ? (noise.nextFloat() * 2.0f - 1.0f) * p.noiseLevel * 0.5f : 0.0f;
        l += sub + nz; r += sub + nz;

        // formant / vocal filter
        if (p.formant > 0.0f)
        {
            float fl = 0, fr = 0;
            static const float bandGain[3] { 1.0f, 0.7f, 0.35f };
            for (int b = 0; b < 3; ++b)
            {
                fl += formL[b].process (l, fg[b], 0.12f).bp * bandGain[b];
                fr += formR[b].process (r, fg[b], 0.12f).bp * bandGain[b];
            }
            l = l + (fl * 1.6f - l) * p.formant;
            r = r + (fr * 1.6f - r) * p.formant;
        }

        // drive into filter
        const float dg = 1.0f + p.drive * 5.0f;
        if (p.drive > 0.001f) { const float inv = 1.0f / std::sqrt (dg); l = fastTanh (l * dg) * inv; r = fastTanh (r * dg) * inv; }

        float ol, orr;
        switch (p.filterType)
        {
            case 0: { auto a = fL1.process (l, g, k).lp; ol = fL2.process (a, g, 1.4142f).lp;
                      auto b = fR1.process (r, g, k).lp; orr = fR2.process (b, g, 1.4142f).lp; break; }
            case 1: ol = fL1.process (l, g, k).lp; orr = fR1.process (r, g, k).lp; break;
            case 2: ol = fL1.process (l, g, k).bp * 1.5f; orr = fR1.process (r, g, k).bp * 1.5f; break;
            default: ol = fL1.process (l, g, k).hp; orr = fR1.process (r, g, k).hp; break;
        }

        float amp = aenv * velGain * accGain * 0.35f * (1.0f - lfoVol);
        left[i]  += ol * amp * (1.0f - juce::jmax (0.0f, lfoPan));
        right[i] += orr * amp * (1.0f + juce::jmin (0.0f, lfoPan));
    }
}
} // namespace ns
