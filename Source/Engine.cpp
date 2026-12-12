#include "Engine.h"

namespace ns
{
static inline float fastTanh (float x)
{
    x = juce::jlimit (-3.0f, 3.0f, x);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

void Engine::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare (sampleRate);
    scratch.setSize (2, juce::jmax (maxBlock, 16));
    delayBuf.setSize (2, (int) (sampleRate * 8.0) + 16);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (maxBlock, 16), 2 };
    chorus.prepare (spec);
    chorus.setRate (0.5f); chorus.setDepth (0.35f); chorus.setCentreDelay (9.0f); chorus.setFeedback (0.0f);
    reverb.prepare (spec);
    pumpGain.reset (sampleRate, 0.002);
    heldNotes.reserve (128);
    pendingOffs.reserve (512);
    transposeKeys.reserve (128);
    events.reserve (1024);
    reset();
}

void Engine::addEvent (const Event& e)
{
    if (events.size() < events.capacity()) events.push_back (e);
}

void Engine::reset()
{
    for (auto& v : voices) v.kill();
    heldNotes.clear();
    pendingOffs.clear();
    transposeKeys.clear();
    delayBuf.clear();
    chorus.reset();
    reverb.reset();
    delayLpL.reset(); delayLpR.reset(); delayHpL.reset(); delayHpR.reset();
    seqWasRunning = false;
    expectedPpq = -1.0;
    transpose = 0;
}

void Engine::noteOn (int note, float vel, bool accent, bool slide, const SoundParams& p)
{
    if (p.polyMode == 0)
    {
        // Poly: re-use a voice with the same note, else a free one, else steal the oldest
        Voice* target = nullptr;
        for (auto& v : voices) if (v.isActive() && v.getNote() == note) { target = &v; break; }
        if (target == nullptr) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {
            target = &voices[0];
            for (auto& v : voices) if (v.age < target->age) target = &v;
            target->kill();
        }
        target->age = ++ageCounter;
        target->start (note, vel, accent, true, p.glide, p);
        return;
    }

    // Mono / Legato: one voice, last-note priority
    auto& v = voices[0];
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
    heldNotes.push_back (note);
    const bool legato = v.isActive() && v.isGateOn() && (p.polyMode == 2 || slide);
    const float glideTime = slide ? juce::jmax (p.glide, 0.07f) : (v.isActive() ? p.glide : 0.0f);
    v.start (note, vel, accent, ! legato, glideTime, p);
}

void Engine::noteOff (int note, const SoundParams& p)
{
    if (p.polyMode != 0)
    {
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
        auto& v = voices[0];
        if (v.isActive() && v.isGateOn() && v.getNote() == note)
        {
            if (heldNotes.empty()) v.release();
            else v.start (heldNotes.back(), 0.8f, false, false, juce::jmax (p.glide, 0.02f), p);   // fall back to the last held key
        }
        return;
    }
    for (auto& v : voices)
        if (v.isActive() && v.isGateOn() && v.getNote() == note)
            v.release();
}

void Engine::allNotesOff()
{
    for (auto& v : voices) if (v.isActive()) v.release();
    heldNotes.clear();
    pendingOffs.clear();
}

void Engine::renderVoices (float* l, float* r, int n, const SoundParams& p, const ModState& m)
{
    for (auto& v : voices) v.render (l, r, n, p, m);
}

static float lfoShape (int shape, double phase, float sh)
{
    const float t = (float) (phase - std::floor (phase));
    switch (shape)
    {
        case 0: return std::sin (juce::MathConstants<float>::twoPi * t);
        case 1: return 1.0f - 4.0f * std::abs (t - 0.5f);
        case 2: return 1.0f - 2.0f * t;
        case 3: return t < 0.5f ? 1.0f : -1.0f;
        default: return sh;
    }
}

void Engine::process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Transport& tr,
                      const SoundParams& p, const GenParams& g, const Pattern* pattern, Role role)
{
    const int numSamples = out.getNumSamples();
    out.clear();
    const double bpm = juce::jlimit (20.0, 999.0, tr.bpm);
    const double ppqPerSample = bpm / 60.0 / sr;
    const double ppqStart = tr.ppq;
    const double ppqEnd = ppqStart + ppqPerSample * numSamples;

    const bool seqRunning = g.on && tr.playing && pattern != nullptr;

    events.clear();   // capacity reserved in prepare(): no allocation here

    // ---- incoming MIDI --------------------------------------------------------
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int off = juce::jlimit (0, numSamples - 1, meta.samplePosition);
        if (seqRunning)
        {
            // keys transpose the running melody (relative to the chosen key)
            if (m.isNoteOn())
            {
                transposeKeys.push_back (m.getNoteNumber());
                int t = ((m.getNoteNumber() % 12) - g.key + 12) % 12;
                if (t > 6) t -= 12;
                transpose = t;
            }
            else if (m.isNoteOff())
            {
                transposeKeys.erase (std::remove (transposeKeys.begin(), transposeKeys.end(), m.getNoteNumber()), transposeKeys.end());
                if (transposeKeys.empty()) transpose = 0;
                else { int t = ((transposeKeys.back() % 12) - g.key + 12) % 12; if (t > 6) t -= 12; transpose = t; }
            }
        }
        else
        {
            if (m.isNoteOn())  addEvent ({ off, true, m.getNoteNumber(), m.getFloatVelocity(), m.getFloatVelocity() > 0.95f, false });
            if (m.isNoteOff()) addEvent ({ off, false, m.getNoteNumber(), 0, false, false });
        }
        if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
    }

    // ---- sequencer ------------------------------------------------------------
    if (seqWasRunning && ! seqRunning)
    {
        for (auto& po : pendingOffs) addEvent ({ 0, false, po.note, 0, false, false });
        pendingOffs.clear();
        transposeKeys.clear(); transpose = 0;
        currentStep = -1;
    }

    if (seqRunning)
    {
        // transport jumped (loop, relocate)? -> release everything
        if (expectedPpq >= 0.0 && std::abs (ppqStart - expectedPpq) > 0.02)
        {
            for (auto& po : pendingOffs) addEvent ({ 0, false, po.note, 0, false, false });
            pendingOffs.clear();
        }

        // swing: delay every odd 16th
        float swing = g.swing;
        if (g.groove == 1) swing += 0.08f;
        if (g.groove == 2) swing += 0.16f;
        const double swingBeats = juce::jlimit (0.0f, 0.75f, swing) * 0.125;

        const double loopStart = std::floor (ppqStart / patternBeats) * patternBeats;
        for (double L : { loopStart, loopStart + patternBeats })
        {
            for (auto& n : pattern->notes)
            {
                double t = L + n.step * 0.25 + ((n.step % 2) == 1 ? swingBeats : 0.0);
                if (t >= ppqStart && t < ppqEnd)
                {
                    const int off = juce::jlimit (0, numSamples - 1, (int) ((t - ppqStart) / ppqPerSample));
                    const int pitch = notePitch (n, role, g.key, g.scale, g.octave, transpose.load());
                    addEvent ({ off, true, pitch, n.velocity, n.accent, n.slide });
                    const double len = n.length * 0.25 * (n.slide ? 1.0 : 0.9);
                    if (pendingOffs.size() < pendingOffs.capacity()) pendingOffs.push_back ({ t + len, pitch });
                }
            }
        }

        // due note-offs
        for (size_t i = 0; i < pendingOffs.size();)
        {
            if (pendingOffs[i].ppq < ppqEnd)
            {
                const int off = juce::jlimit (0, numSamples - 1, (int) ((pendingOffs[i].ppq - ppqStart) / ppqPerSample));
                addEvent ({ off, false, pendingOffs[i].note, 0, false, false });
                pendingOffs[i] = pendingOffs.back();
                pendingOffs.pop_back();
            }
            else ++i;
        }

        currentStep = (int) (std::fmod (ppqStart, patternBeats) * 4.0);
        expectedPpq = ppqEnd;
    }
    else
        expectedPpq = -1.0;

    seqWasRunning = seqRunning;

    // offs before ons at the same sample, so repeated notes retrigger cleanly
    // insertion sort: stable, allocation free, events are few and mostly ordered
    for (size_t i = 1; i < events.size(); ++i)
    {
        Event e = events[i];
        size_t j = i;
        auto before = [] (const Event& a, const Event& b) { return a.offset < b.offset || (a.offset == b.offset && ! a.on && b.on); };
        while (j > 0 && before (e, events[j - 1])) { events[j] = events[j - 1]; --j; }
        events[j] = e;
    }

    // ---- LFO (tempo synced, follows the song position) ---------------------
    ModState mod;
    mod.lfoTarget = p.lfoTarget;
    mod.lfoDepth = p.lfoDepth;
    const double lfoBeats = syncBeats[juce::jlimit (0, 12, p.lfoRate)];

    // ---- render in chunks between events -----------------------------------------
    auto* L = out.getWritePointer (0);
    auto* R = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;
    scratch.clear();
    auto* sl = scratch.getWritePointer (0);
    auto* srr = scratch.getWritePointer (1);

    int pos = 0;
    size_t ev = 0;
    while (pos < numSamples)
    {
        while (ev < events.size() && events[ev].offset <= pos)
        {
            auto& e = events[ev++];
            if (e.on) noteOn (e.note, e.vel, e.accent, e.slide, p);
            else noteOff (e.note, p);
        }
        int end = ev < events.size() ? events[ev].offset : numSamples;
        end = juce::jmin (end, pos + 32);   // LFO control rate
        if (end <= pos) end = pos + 1;

        const double phase = (ppqStart + ppqPerSample * pos) / lfoBeats;
        const int cycle = (int) std::floor (phase);
        if (cycle != lastShCycle) { lastShCycle = cycle; shValue = rng.nextFloat() * 2.0f - 1.0f; }
        mod.lfo = lfoShape (p.lfoShape, phase, shValue);

        renderVoices (sl + pos, srr + pos, end - pos, p, mod);
        pos = end;
    }

    juce::FloatVectorOperations::copy (L, sl, numSamples);
    if (R != nullptr) juce::FloatVectorOperations::copy (R, srr, numSamples);

    processFx (out, p, tr, ppqStart, ppqPerSample);
}

void Engine::processFx (juce::AudioBuffer<float>& buf, const SoundParams& p, const Transport& tr, double ppqStart, double ppqPerSample)
{
    const int n = buf.getNumSamples();
    if (buf.getNumChannels() < 2) return;
    auto* l = buf.getWritePointer (0);
    auto* r = buf.getWritePointer (1);

    // Saturation
    if (p.sat > 0.001f)
    {
        const float d = 1.0f + p.sat * 6.0f, norm = 1.0f / fastTanh (d * 0.5f);
        for (int i = 0; i < n; ++i)
        {
            l[i] = l[i] + (fastTanh (l[i] * d) * norm * 0.5f - l[i]) * p.sat;
            r[i] = r[i] + (fastTanh (r[i] * d) * norm * 0.5f - r[i]) * p.sat;
        }
    }

    // Bitcrush
    if (p.crush > 0.001f)
    {
        const float levels = std::exp2 (16.0f - p.crush * 12.0f);
        const int hold = 1 + (int) (p.crush * p.crush * 20.0f);
        for (int i = 0; i < n; ++i)
        {
            if (crushCounter-- <= 0)
            {
                crushCounter = hold - 1;
                crushHoldL = std::round (l[i] * levels) / levels;
                crushHoldR = std::round (r[i] * levels) / levels;
            }
            l[i] = l[i] + (crushHoldL - l[i]) * juce::jmin (1.0f, p.crush * 2.0f);
            r[i] = r[i] + (crushHoldR - r[i]) * juce::jmin (1.0f, p.crush * 2.0f);
        }
    }

    juce::dsp::AudioBlock<float> block (buf);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // Chorus
    if (p.chorus > 0.001f)
    {
        chorus.setMix (p.chorus * 0.6f);
        chorus.process (ctx);
    }

    // Tempo-synced ping-pong delay
    if (p.delayMix > 0.001f)
    {
        const int dlen = delayBuf.getNumSamples();
        const double secs = syncBeats[juce::jlimit (0, 12, p.delayTime)] * 60.0 / juce::jlimit (20.0, 999.0, tr.bpm);
        const int dsamp = juce::jlimit (1, dlen - 2, (int) (secs * sr));
        auto* dl = delayBuf.getWritePointer (0);
        auto* dr = delayBuf.getWritePointer (1);
        const float glp = std::tan (juce::MathConstants<float>::pi * 4500.0f / (float) sr);
        const float ghp = std::tan (juce::MathConstants<float>::pi * 250.0f / (float) sr);
        for (int i = 0; i < n; ++i)
        {
            int rp = delayWrite - dsamp; if (rp < 0) rp += dlen;
            float yl = dl[rp], yr = dr[rp];
            float fl = delayHpL.process (delayLpL.process (yr, glp, 1.2f).lp, ghp, 1.2f).hp;   // cross = ping-pong
            float fr = delayHpR.process (delayLpR.process (yl, glp, 1.2f).lp, ghp, 1.2f).hp;
            dl[delayWrite] = 0.5f * (l[i] + r[i]) + fl * p.delayFb;
            dr[delayWrite] = fr * p.delayFb;
            if (++delayWrite >= dlen) delayWrite = 0;
            l[i] += yl * p.delayMix;
            r[i] += yr * p.delayMix;
        }
    }

    // Reverb
    if (p.reverbMix > 0.001f)
    {
        juce::dsp::Reverb::Parameters rp;
        rp.roomSize = 0.45f + p.reverbSize * 0.53f;
        rp.damping = 0.55f;
        rp.wetLevel = p.reverbMix * 0.6f;
        rp.dryLevel = 1.0f - p.reverbMix * 0.35f;
        rp.width = 1.0f;
        reverb.setParameters (rp);
        reverb.process (ctx);
    }

    // Stereo width + sidechain pump + volume
    const float vol = juce::Decibels::decibelsToGain (p.volume);
    for (int i = 0; i < n; ++i)
    {
        float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]) * p.width;
        float gain = vol;
        if (p.pump > 0.001f && (i & 15) == 0)
        {
            const double beat = ppqStart + ppqPerSample * i;
            const float ph = (float) (beat - std::floor (beat));
            const float duck = ph < 0.02f ? ph / 0.02f : std::pow (juce::jmax (0.0f, 1.0f - (ph - 0.02f) / 0.5f), 1.6f);
            pumpGain.setTargetValue (1.0f - p.pump * 0.9f * duck);
        }
        else if (p.pump <= 0.001f) pumpGain.setTargetValue (1.0f);
        gain *= pumpGain.getNextValue();

        float a = (m + s) * gain, b = (m - s) * gain;
        // gentle safety clipper
        auto soft = [] (float x) { return std::abs (x) < 0.9f ? x : std::copysign (0.9f + 0.1f * fastTanh ((std::abs (x) - 0.9f) * 10.0f), x); };
        l[i] = soft (a); r[i] = soft (b);
    }
}
} // namespace ns
