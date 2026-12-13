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

inline float wrap (float x) { return x - std::floor (x); }

inline float lookup (const float* t, float phase)
{
    const float x = phase * tableSize;
    const int i = juce::jlimit (0, tableSize - 1, (int) x);
    const float f = x - (float) i;
    return t[i] + f * (t[i + 1] - t[i]);
}
} // namespace

void Voice::prepare (double sampleRate)
{
    sr = sampleRate;
    ampEnv.setSampleRate (sampleRate);
    filtEnv.setSampleRate (sampleRate);
    tables();
    kill();
}

void Voice::updateEnvelopes (const SoundParams& p)
{
    ampEnv.setParameters ({ p.aA, p.aD, p.aS, p.aR });
    filtEnv.setParameters ({ p.fA, p.fD, p.fS, p.fR });
}

void Voice::start (int n, float vel, bool acc, bool retrigger, float glideSeconds, const SoundParams& p, int fx)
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
        for (int i = 0; i < maxUnison; ++i) { ph1[i] = noise.nextFloat(); ph2[i] = noise.nextFloat(); }
        subPhase = 0.0f;
        fL1.reset(); fL2.reset(); fR1.reset(); fR2.reset(); ladL.reset(); ladR.reset();
        for (auto& f : formL) f.reset();
        for (auto& f : formR) f.reset();
    }

    if (retrigger || ! active)
    {
        ampEnv.noteOn();
        filtEnv.noteOn();
        pEnv = 1.0f;
        // analog drift: every note starts a little different
        driftPitch = (noise.nextFloat() - 0.5f) * 0.16f * p.drift;
        driftCut = (noise.nextFloat() - 0.5f) * 0.25f * p.drift;
    }
    dropActive = (fx & 4) != 0;
    dropVal = 0.0f;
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

float Voice::oscSample (int wave, float t, float dt, float pw, float shape, float fmIndex, int ratio) const
{
    switch (wave)
    {
        case 0: case 7: return sawBlep (t, dt);
        case 1: { float s = t < 0.5f ? 1.0f : -1.0f; s += polyBlep (t, dt); float t2 = t + 0.5f; if (t2 >= 1.0f) t2 -= 1.0f; s -= polyBlep (t2, dt); return s; }
        case 2: { float s = t < pw ? 1.0f : -1.0f; s += polyBlep (t, dt); float t2 = t + (1.0f - pw); if (t2 >= 1.0f) t2 -= 1.0f; s -= polyBlep (t2, dt); return s; }
        case 3: return 4.0f * std::abs (t - 0.5f) - 1.0f;
        case 4: return lookup (tables().sine, t);
        case 5:
        {
            const float o = lookup (tables().organ, t);
            return dt < 0.05f ? o : o * 0.7f + 0.3f * lookup (tables().sine, t);
        }
        case 6:
        {
            float t2 = t * 2.0f; if (t2 >= 1.0f) t2 -= 1.0f;
            return 0.6f * sawBlep (t, dt) + 0.4f * sawBlep (t2, juce::jmin (0.5f, dt * 2.0f));
        }
        case 8:
        {   // 2-operator FM: bells, e-pianos, kalimba
            const float m = lookup (tables().sine, wrap (t * (float) ratio));
            return lookup (tables().sine, wrap (t + fmIndex * 0.16f * m));
        }
        case 9:
        {   // hard sync: slave saw at 1..4x the master frequency
            const float ts = wrap (t * (1.0f + shape * 3.0f));
            return 2.0f * ts - 1.0f;
        }
        case 10:
        {   // wavefolder on a triangle
            const float tri = 4.0f * std::abs (t - 0.5f) - 1.0f;
            return lookup (tables().sine, wrap (tri * (0.25f + shape * 1.25f)));
        }
    }
    return 0.0f;
}

void Voice::render (float* left, float* right, int numSamples, const SoundParams& p, const ModState& mod)
{
    if (! active) return;
    // Only while the key is held: JUCE's ADSR recalculates the release rate from the sustain level,
    // so with sustain 0 a parameter update during the release would cut the note (a click).
    if (gate) updateEnvelopes (p);

    const bool supersaw = p.osc1Wave == 7 || p.osc2Wave == 7;
    const int uni = supersaw ? maxUnison : juce::jlimit (1, maxUnison, p.unison);
    const float uniDet = supersaw ? juce::jmax (p.uniDetune, 0.35f) : p.uniDetune;
    const float uniNorm = 1.0f / std::sqrt ((float) uni);
    const float osc1Gain = 1.0f - p.oscMix, osc2Gain = p.oscMix;
    const float velGain = (1.0f - p.velSens) + p.velSens * velocity;
    const float accGain = accent ? 1.0f + p.accent * 0.45f : 1.0f;
    const float accEnv  = accent ? 1.0f + p.accent : 1.0f;
    const float nyq = (float) sr * 0.5f;
    const float pCoeff = std::exp (-1.0f / (juce::jmax (0.002f, p.pEnvDecay) * (float) sr));
    const float dropCoeff = 1.0f - std::exp (-8.0f / (0.18f * (float) sr));   // per control step (8 samples)

    osc2Ratio = std::exp2 ((p.osc2Semi + p.osc2Detune / 100.0f) / 12.0f);
    for (int u = 0; u < uni; ++u)
    {
        uniSpread[u] = uni == 1 ? 0.0f : (2.0f * (float) u / (float) (uni - 1) - 1.0f);
        uniRatio[u] = std::exp2 (uniSpread[u] * uniDet * 0.5f / 12.0f);
    }

    static const float F[5][3] { { 800, 1150, 2900 }, { 400, 1600, 2700 }, { 350, 2300, 3000 }, { 450, 800, 2830 }, { 325, 700, 2530 } };
    int forceControl = 1;

    for (int i = 0; i < numSamples; ++i)
    {
        if (glideCoeff > 0.0f) currentPitch = targetPitch + (currentPitch - targetPitch) * glideCoeff;
        else currentPitch = targetPitch;

        const float fenv = filtEnv.getNextSample();
        const float aenv = ampEnv.getNextSample();
        if (! ampEnv.isActive()) { active = gate = false; return; }
        pEnv *= pCoeff;

        if (--controlCounter <= 0 || forceControl)
        {
            controlCounter = 8;
            forceControl = 0;

            // ---- modulation: LFO 1, LFO 2 and the two matrix slots ----------------
            float mCut = 0, mPitch = 0, mVol = 0, mPan = 0, mVowel = 0, mShape = 0, mReso = 0;
            auto route = [&] (int target, float v)
            {
                switch (target)
                {
                    case 0: mCut += v * 3.0f; break;
                    case 1: mPitch += v; break;
                    case 2: mVol += std::abs (v); break;
                    case 3: mPan += v; break;
                    case 4: mVowel += v * 0.5f; break;
                    case 5: mShape += v * 0.5f; break;
                    case 6: mReso += v * 0.5f; break;
                }
            };
            route (p.lfoTarget, mod.lfo * p.lfoDepth);
            route (p.lfo2Target, mod.lfo2 * p.lfo2Depth);
            for (int s = 0; s < 2; ++s)
            {
                if (std::abs (p.mAmt[s]) < 0.001f) continue;
                float src = 0;
                switch (p.mSrc[s]) { case 0: src = mod.lfo; break; case 1: src = mod.lfo2; break; case 2: src = fenv; break; case 3: src = velocity; break; default: src = mod.modWheel; break; }
                float a = p.mAmt[s] * src;
                if (p.mDst[s] == 0) a *= 1.4f;      // matrix -> cutoff up to ~4 octaves
                if (p.mDst[s] == 1) a *= 12.0f;     // matrix -> pitch up to an octave
                route (p.mDst[s], a);
            }
            cShape = juce::jlimit (0.0f, 1.0f, p.shape + mShape);
            cFmIdx = cShape * 6.0f * (0.35f + 0.65f * fenv);
            cVolMod = juce::jlimit (0.0f, 1.0f, mVol);
            cPan = juce::jlimit (-1.0f, 1.0f, mPan);

            // ---- analog drift: slow random wander --------------------------------
            if (p.drift > 0.001f)
            {
                driftWalk += (noise.nextFloat() - 0.5f) * 0.02f;
                driftWalk *= 0.998f;
                driftWalk = juce::jlimit (-1.0f, 1.0f, driftWalk);
            }
            if (dropActive) dropVal += (1.0f - dropVal) * dropCoeff;

            // ---- filter coefficients --------------------------------------------------
            float octs = p.envAmt * fenv * 6.0f * accEnv + p.keyTrack * (currentPitch - 60.0f) / 12.0f + mCut + mod.arcCut + driftCut;
            float fc = juce::jlimit (20.0f, nyq * 0.9f, p.cutoff * std::exp2 (octs));
            g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
            G = g / (1.0f + g);
            const float reso = juce::jlimit (0.0f, 1.0f, p.reso + mReso);
            k = 1.0f / (0.5f + reso * reso * 18.0f);
            ladK = reso * (p.filterType == 5 ? 3.7f : 3.95f);

            if (p.formant > 0.0f)
            {
                const float vow = juce::jlimit (0.0f, 1.0f, p.vowel + mVowel) * 3.999f;
                const int vi = (int) vow; const float vf = vow - (float) vi;
                for (int b = 0; b < 3; ++b)
                {
                    const float ff = F[vi][b] + (F[juce::jmin (vi + 1, 4)][b] - F[vi][b]) * vf;
                    fg[b] = std::tan (juce::MathConstants<float>::pi * juce::jmin (ff, nyq * 0.9f) / (float) sr);
                }
            }

            // ---- pitch: glide, LFO, pitch envelope, drop, drift --------------------
            const float pitch = currentPitch + mPitch + p.pEnvAmt * pEnv - 12.0f * dropVal
                              + driftPitch + driftWalk * 0.12f * p.drift;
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
            float s = 0.0f;
            if (osc1Gain > 0.001f) s += osc1Gain * oscSample (p.osc1Wave, ph1[u], dt1, p.pulseWidth, cShape, cFmIdx, p.fmRatio);
            if (osc2Gain > 0.001f) s += osc2Gain * oscSample (p.osc2Wave, ph2[u], dt2, p.pulseWidth, cShape, cFmIdx, p.fmRatio);
            ph1[u] += dt1; if (ph1[u] >= 1.0f) ph1[u] -= 1.0f;
            ph2[u] += dt2; if (ph2[u] >= 1.0f) ph2[u] -= 1.0f;

            const float pan = uniSpread[u] * p.uniWidth;
            l += s * (1.0f - juce::jmax (0.0f, pan));
            r += s * (1.0f + juce::jmin (0.0f, pan));
        }
        l *= uniNorm; r *= uniNorm;

        float sub = 0.0f;
        if (p.subLevel > 0.001f)
        {
            sub = lookup (tables().sine, subPhase) * p.subLevel;
            subPhase += subDt; if (subPhase >= 1.0f) subPhase -= 1.0f;
        }
        const float nz = p.noiseLevel > 0.001f ? (noise.nextFloat() * 2.0f - 1.0f) * p.noiseLevel * 0.5f : 0.0f;
        l += sub + nz; r += sub + nz;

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

        const float dg = 1.0f + p.drive * 5.0f;
        if (p.drive > 0.001f && p.filterType < 4) { const float inv = 1.0f / std::sqrt (dg); l = fastTanh (l * dg) * inv; r = fastTanh (r * dg) * inv; }

        float ol, orr;
        switch (p.filterType)
        {
            case 0: { auto a = fL1.process (l, g, k).lp; ol = fL2.process (a, g, 1.4142f).lp;
                      auto b = fR1.process (r, g, k).lp; orr = fR2.process (b, g, 1.4142f).lp; break; }
            case 1: ol = fL1.process (l, g, k).lp; orr = fR1.process (r, g, k).lp; break;
            case 2: ol = fL1.process (l, g, k).bp * 1.5f; orr = fR1.process (r, g, k).bp * 1.5f; break;
            case 3: ol = fL1.process (l, g, k).hp; orr = fR1.process (r, g, k).hp; break;
            case 4: ol = ladL.process (l, G, ladK, 1.0f + p.drive * 2.0f, 4); orr = ladR.process (r, G, ladK, 1.0f + p.drive * 2.0f, 4); break;
            case 5: ol = ladL.process (l, G, ladK, 1.5f + p.drive * 4.0f, 3); orr = ladR.process (r, G, ladK, 1.5f + p.drive * 4.0f, 3); break;
            default:
            {   // vintage: 12 dB SVF with saturated resonance
                ol = fL1.process (l * (1.0f + p.drive), g, k).lp; fL1.ic1 = fastTanh (fL1.ic1);
                orr = fR1.process (r * (1.0f + p.drive), g, k).lp; fR1.ic1 = fastTanh (fR1.ic1);
                break;
            }
        }

        const float amp = aenv * velGain * accGain * 0.35f * (1.0f - cVolMod);
        left[i]  += ol * amp * (1.0f - juce::jmax (0.0f, cPan));
        right[i] += orr * amp * (1.0f + juce::jmin (0.0f, cPan));
    }
}
} // namespace ns
