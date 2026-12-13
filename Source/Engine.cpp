#include "Engine.h"

namespace ns
{
void Engine::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    // voices run at twice the sample rate: the analog filter models and the oscillators stay clean
    for (auto& v : voices) v.prepare (sampleRate * 2.0);
    maxChunk = juce::jlimit (16, 4096, maxBlock);
    scratch.setSize (2, maxChunk);
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    oversampler->initProcessing ((size_t) maxChunk);
    chunkMidi.ensureSize (4096);
    delayBuf.setSize (2, (int) (sampleRate * 8.0) + 16);
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxChunk, 2 };
    chorus.prepare (spec);
    chorus.setRate (0.5f); chorus.setDepth (0.35f); chorus.setCentreDelay (9.0f); chorus.setFeedback (0.0f);
    vintage.prepare (sampleRate);
    hall.prepare (sampleRate);
    pumpGain.reset (sampleRate, 0.002);
    heldNotes.reserve (128);
    pendingOffs.reserve (1024);
    triggerKeys.reserve (128);
    events.reserve (2048);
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
    triggerKeys.clear();
    delayBuf.clear();
    delayWrite = 0;
    chorus.reset();
    vintage.reset();
    hall.reset();
    if (oversampler) oversampler->reset();
    delayLpL.reset(); delayLpR.reset(); delayHpL.reset(); delayHpR.reset();
    seqWasRunning = false;
    expectedPpq = -1.0;
    transpose = 0;
    throwEnv = 0.0f;
}

void Engine::noteOn (int note, float vel, bool accent, bool slide, int fx, const SoundParams& p)
{
    if (p.polyMode == 0)
    {
        Voice* target = nullptr;
        for (auto& v : voices) if (v.isActive() && v.getNote() == note) { target = &v; break; }
        if (target == nullptr) for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
        if (target == nullptr)
        {   // steal the oldest released voice first, else the oldest one
            for (auto& v : voices) if (! v.isGateOn() && (target == nullptr || v.age < target->age)) target = &v;
            if (target == nullptr) { target = &voices[0]; for (auto& v : voices) if (v.age < target->age) target = &v; }
            // no kill(): the stolen voice keeps its envelope level, oscillator phase and filter state,
            // so the new note starts without a click
            target->release();
        }
        target->age = ++ageCounter;
        target->start (note, vel, accent, true, p.glide, p, fx);
        return;
    }

    auto& v = voices[0];
    heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), note), heldNotes.end());
    if (heldNotes.size() < heldNotes.capacity()) heldNotes.push_back (note);
    const bool legato = v.isActive() && v.isGateOn() && (p.polyMode == 2 || slide);
    const float glideTime = slide ? juce::jmax (p.glide, 0.07f) : (v.isActive() ? p.glide : 0.0f);
    v.start (note, vel, accent, ! legato, glideTime, p, fx);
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
            else v.start (heldNotes.back(), 0.8f, false, false, juce::jmax (p.glide, 0.02f), p);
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

/** Filter offset in octaves over the 8 bars: closed at the start, opening, then a sweep in bars 7-8. */
static float arcCurve (double beatInPattern)
{
    const double b = beatInPattern;
    if (b < 24.0) return (float) (-1.0 + b / 24.0);
    return (float) ((b - 24.0) / 8.0 * 1.4);
}

static int transposeFor (int noteNumber, int key)
{
    int t = ((noteNumber % 12) - key + 12) % 12;
    return t > 6 ? t - 12 : t;
}

void Engine::process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Transport& tr,
                      const SoundParams& p, const GenParams& g, const Pattern* pattern, Role role)
{
    const int total = out.getNumSamples();
    if (out.getNumChannels() < 2 || total <= 0) { out.clear(); return; }

    if (total <= maxChunk)
        processChunk (out, midi, tr, p, g, pattern, role);
    else
    {
        // the host sent a bigger block than announced: render it in pieces, never past our buffers
        const double ppqPerSample = juce::jlimit (20.0, 999.0, tr.bpm) / 60.0 / sr;
        for (int start = 0; start < total; start += maxChunk)
        {
            const int n = juce::jmin (maxChunk, total - start);
            chunkMidi.clear();
            for (const auto meta : midi)
                if (meta.samplePosition >= start && meta.samplePosition < start + n)
                    chunkMidi.addEvent (meta.data, meta.numBytes, meta.samplePosition - start);
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, start, n);
            Transport t = tr; t.ppq = tr.ppq + ppqPerSample * start;
            processChunk (view, chunkMidi, t, p, g, pattern, role);
        }
    }

    // safety net: if anything ever blows up (NaN or runaway feedback), silence it and start the effects fresh
    bool broken = false;
    for (int c = 0; c < 2 && ! broken; ++c)
    {
        const float* d = out.getReadPointer (c);
        for (int i = 0; i < total; ++i)
            if (! std::isfinite (d[i]) || std::abs (d[i]) > 8.0f) { broken = true; break; }
    }
    if (broken)
    {
        out.clear();
        for (auto& v : voices) v.kill();      // held keys stay, so Note mode keeps running
        delayBuf.clear(); chorus.reset(); vintage.reset(); hall.reset();
        delayLpL.reset(); delayLpR.reset(); delayHpL.reset(); delayHpR.reset();
        cleanL = cleanR = 0; crushHoldL = crushHoldR = 0; throwEnv = 0.0f;
    }
}

void Engine::processChunk (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Transport& tr,
                           const SoundParams& p, const GenParams& g, const Pattern* pattern, Role role)
{
    const int numSamples = out.getNumSamples();
    out.clear();
    const double bpm = juce::jlimit (20.0, 999.0, tr.bpm);
    const double ppqPerSample = bpm / 60.0 / sr;
    const double ppqStart = tr.ppq;
    const double ppqEnd = ppqStart + ppqPerSample * numSamples;

    events.clear();

    // ---- incoming MIDI: with the generator on, keys start / transpose the melody --------
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int off = juce::jlimit (0, numSamples - 1, meta.samplePosition);
        if (m.isController() && m.getControllerNumber() == 1) modWheel = (float) m.getControllerValue() / 127.0f;
        if (m.isAllNotesOff() || m.isAllSoundOff()) { allNotesOff(); triggerKeys.clear(); }

        if (g.on && pattern != nullptr)
        {
            if (m.isNoteOn())
            {
                if (triggerKeys.size() < triggerKeys.capacity()) triggerKeys.push_back (m.getNoteNumber());
                transpose = transposeFor (m.getNoteNumber(), g.key);
            }
            else if (m.isNoteOff())
            {
                triggerKeys.erase (std::remove (triggerKeys.begin(), triggerKeys.end(), m.getNoteNumber()), triggerKeys.end());
                transpose = triggerKeys.empty() ? 0 : transposeFor (triggerKeys.back(), g.key);
            }
        }
        else
        {
            if (m.isNoteOn())  addEvent ({ off, true, m.getNoteNumber(), m.getFloatVelocity(), m.getFloatVelocity() > 0.95f, false, 0 });
            if (m.isNoteOff()) addEvent ({ off, false, m.getNoteNumber(), 0, false, false, 0 });
        }
    }

    const bool noteGate = g.trigger == 0 || ! triggerKeys.empty();
    const bool seqRunning = g.on && pattern != nullptr && ((tr.playing && noteGate) || tr.forced);
    waitingForNote = g.on && tr.playing && ! noteGate && ! tr.forced;

    if (seqWasRunning && ! seqRunning)
    {
        for (auto& po : pendingOffs) addEvent ({ 0, false, po.note, 0, false, false, 0 });
        pendingOffs.clear();
        if (! noteGate) transpose = 0;
        currentStep = -1;
    }

    // ---- sequencer ------------------------------------------------------------------
    if (seqRunning)
    {
        if (expectedPpq >= 0.0 && std::abs (ppqStart - expectedPpq) > 0.02)
        {
            for (auto& po : pendingOffs) addEvent ({ 0, false, po.note, 0, false, false, 0 });
            pendingOffs.clear();
        }

        float swing = g.swing;
        if (g.groove == 1) swing += 0.08f;
        if (g.groove == 2) swing += 0.16f;
        const double swingBeats = juce::jlimit (0.0f, 0.75f, swing) * 0.125;
        const int n = (int) scaleIntervals (g.scale).size();
        const bool harmonyRole = role == Role::Pluck || role == Role::Lead || role == Role::Arp;

        auto schedule = [&] (double t, double len, int pitch, float vel, bool accent, bool slide, int fx)
        {
            if (t < ppqStart || t >= ppqEnd) return;
            const int off = juce::jlimit (0, numSamples - 1, (int) ((t - ppqStart) / ppqPerSample));
            addEvent ({ off, true, pitch, vel, accent, slide, fx });
            if (pendingOffs.size() < pendingOffs.capacity()) pendingOffs.push_back ({ t + len, pitch });
        };

        const double loopStart = std::floor (ppqStart / patternBeats) * patternBeats;
        for (double L : { loopStart, loopStart + patternBeats })
        {
            for (auto& nt : pattern->notes)
            {
                const double t = L + nt.step * 0.25 + ((nt.step % 2) == 1 ? swingBeats : 0.0);
                if (t >= ppqEnd + 0.5 || t + 0.5 < ppqStart) continue;

                // gap fillers only with Ear Candy, and quieter the lower it is
                float vel = nt.velocity;
                if (nt.fx & fxGhost)
                {
                    if (g.candy < 0.12f) continue;
                    vel *= juce::jlimit (0.3f, 1.0f, 0.5f + g.candy * 0.6f);
                }

                int pitch = notePitch (nt, role, g.key, g.scale, g.octave, transpose.load());
                int fx = g.candy > 0.3f ? nt.fx : 0;
                if (fx & fxOctave) pitch = juce::jmin (127, pitch + 12);
                const double len = nt.length * 0.25 * (nt.slide ? 1.0 : 0.9);

                if ((fx & fxRatchet) && g.candy > 0.4f)
                {
                    const int reps = g.candy > 0.75f ? 4 : 3;
                    for (int k = 0; k < reps; ++k)
                        schedule (t + k * 0.125, 0.1, pitch, vel * (1.0f - 0.12f * (float) k), nt.accent, false, fx & fxDrop);
                }
                else
                    schedule (t, len, pitch, vel, nt.accent, nt.slide, fx);

                if ((nt.fx & fxThrow) && g.candy > 0.05f && t >= ppqStart && t < ppqEnd)
                {
                    throwEnv = 1.0f;
                    throwAmount = g.candy;
                }

                // second voice in the second half of the 8 bars
                if (g.harmony > 0 && harmonyRole && nt.step >= 64 && ! (nt.fx & fxGhost))
                {
                    auto addDeg = [&] (int extra)
                    {
                        Note h = nt; h.degree += extra;
                        int hp = notePitch (h, role, g.key, g.scale, g.octave, transpose.load());
                        if (fx & fxOctave) hp += 12;
                        schedule (t, len, juce::jmin (127, hp), vel * 0.75f, false, false, 0);
                    };
                    if (g.harmony == 1 || g.harmony == 4) addDeg (2);
                    if (g.harmony == 2) addDeg (4);
                    if (g.harmony == 3 || g.harmony == 4) addDeg (n);
                }
            }
        }

        for (size_t i = 0; i < pendingOffs.size();)
        {
            if (pendingOffs[i].ppq < ppqEnd)
            {
                const int off = juce::jlimit (0, numSamples - 1, (int) ((pendingOffs[i].ppq - ppqStart) / ppqPerSample));
                addEvent ({ off, false, pendingOffs[i].note, 0, false, false, 0 });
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

    // stable, allocation-free ordering: offs before ons at the same sample
    for (size_t i = 1; i < events.size(); ++i)
    {
        Event e = events[i];
        size_t j = i;
        auto before = [] (const Event& a, const Event& b) { return a.offset < b.offset || (a.offset == b.offset && ! a.on && b.on); };
        while (j > 0 && before (e, events[j - 1])) { events[j] = events[j - 1]; --j; }
        events[j] = e;
    }

    // ---- render voices in chunks between events ------------------------------------
    ModState mod;
    mod.modWheel = modWheel;
    const double lfoBeats[2] { syncBeats[juce::jlimit (0, 12, p.lfoRate)], syncBeats[juce::jlimit (0, 12, p.lfo2Rate)] };
    const int lfoShapes[2] { p.lfoShape, p.lfo2Shape };

    scratch.clear();
    auto* sl = scratch.getWritePointer (0);
    auto* srr = scratch.getWritePointer (1);
    juce::dsp::AudioBlock<float> baseBlock (scratch.getArrayOfWritePointers(), 2, (size_t) numSamples);
    auto upBlock = oversampler->processSamplesUp (baseBlock);     // 2x buffer for the voices
    upBlock.clear();
    float* ol = upBlock.getChannelPointer (0);
    float* orr = upBlock.getChannelPointer (1);

    int pos = 0;
    size_t ev = 0;
    while (pos < numSamples)
    {
        while (ev < events.size() && events[ev].offset <= pos)
        {
            auto& e = events[ev++];
            if (e.on) noteOn (e.note, e.vel, e.accent, e.slide, e.fx, p);
            else noteOff (e.note, p);
        }
        int end = ev < events.size() ? events[ev].offset : numSamples;
        end = juce::jmin (end, pos + 32);
        if (end <= pos) end = pos + 1;

        const double beat = ppqStart + ppqPerSample * pos;
        float lfoVals[2];
        for (int l = 0; l < 2; ++l)
        {
            const double phase = beat / lfoBeats[l];
            const int cycle = (int) std::floor (phase);
            if (cycle != lastShCycle[l]) { lastShCycle[l] = cycle; shValue[l] = rng.nextFloat() * 2.0f - 1.0f; }
            lfoVals[l] = lfoShape (lfoShapes[l], phase, shValue[l]);
        }
        mod.lfo = lfoVals[0];
        mod.lfo2 = lfoVals[1];
        mod.arcCut = seqRunning ? g.arc * arcCurve (std::fmod (beat, patternBeats)) : 0.0f;

        for (auto& v : voices) v.render (ol + 2 * pos, orr + 2 * pos, 2 * (end - pos), p, mod);
        pos = end;
    }
    oversampler->processSamplesDown (baseBlock);

    // ---- rhythmic gate (before the effects, so echoes and reverb ring through) ----
    if (p.gate > 0.001f)
    {
        const auto bits = gatePatterns[juce::jlimit (0, 5, p.gatePattern)];
        const float coeff = 1.0f - std::exp (-1.0f / (0.003f * (float) sr));
        for (int i = 0; i < numSamples; ++i)
        {
            const double b = ppqStart + ppqPerSample * i;
            const int step = ((int) std::floor (b * 4.0)) & 15;
            const bool open = ((bits >> (15 - step)) & 1) != 0;
            const float target = open ? 1.0f : 1.0f - p.gate;
            gateGain += (target - gateGain) * coeff;
            sl[i] *= gateGain; srr[i] *= gateGain;
        }
    }

    auto* L = out.getWritePointer (0);
    juce::FloatVectorOperations::copy (L, sl, numSamples);
    if (out.getNumChannels() > 1) juce::FloatVectorOperations::copy (out.getWritePointer (1), srr, numSamples);

    if (pattern != fxPattern)
    {   // how busy is the figure? (distinct, non-ghost onsets per bar)
        fxPattern = pattern;
        int onsets = 0, last = -1;
        if (pattern != nullptr)
            for (auto& nt : pattern->notes)
                if (! (nt.fx & fxGhost) && nt.step != last) { ++onsets; last = nt.step; }
        fxDense = juce::jlimit (0.0f, 1.0f, (float) onsets / 8.0f / 10.0f);
    }
    cleanLows = role != Role::Bass && role != Role::Perc && role != Role::FX;
    processFx (out, p, tr, ppqStart, ppqPerSample);
}

void Engine::processFx (juce::AudioBuffer<float>& buf, const SoundParams& p, const Transport& tr, double ppqStart, double ppqPerSample)
{
    const int n = buf.getNumSamples();
    if (buf.getNumChannels() < 2) return;
    auto* l = buf.getWritePointer (0);
    auto* r = buf.getWritePointer (1);

    // ---- Auto-FX: the effects follow the rhythm. Sparse figures get long echoes and space,
    //      busy ones stay drier so the groove keeps its punch.
    float dlMix = p.delayMix, dlFb = p.delayFb, rvMix = p.reverbMix;
    if (p.autoFx)
    {
        const float sparse = juce::jlimit (0.0f, 1.0f, (0.55f - fxDense) / 0.4f);
        const float busy   = juce::jlimit (0.0f, 1.0f, (fxDense - 0.55f) / 0.35f);
        dlMix = juce::jlimit (0.0f, 1.0f, dlMix * (1.0f + 0.45f * sparse - 0.5f * busy));
        dlFb  = juce::jlimit (0.0f, 0.9f, dlFb + 0.12f * sparse - 0.15f * busy);
        rvMix = juce::jlimit (0.0f, 1.0f, rvMix * (1.0f + 0.35f * sparse - 0.4f * busy));
    }

    // ---- keep the low end clean: everything that is not a bass loses its rumble
    if (cleanLows)
    {
        const float a = 2.0f * juce::MathConstants<float>::pi * 110.0f / (float) sr;
        for (int i = 0; i < n; ++i) { cleanL += (l[i] - cleanL) * a; cleanR += (r[i] - cleanR) * a; l[i] -= cleanL; r[i] -= cleanR; }
    }

    if (p.sat > 0.001f)
    {
        const float d = 1.0f + p.sat * 6.0f, norm = 1.0f / fastTanh (d * 0.5f);
        for (int i = 0; i < n; ++i)
        {
            l[i] = l[i] + (fastTanh (l[i] * d) * norm * 0.5f - l[i]) * p.sat;
            r[i] = r[i] + (fastTanh (r[i] * d) * norm * 0.5f - r[i]) * p.sat;
        }
    }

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

    if (p.chorus > 0.001f)
    {
        if (p.chorusMode == 1)
            for (int i = 0; i < n; ++i) vintage.process (l[i], r[i], p.chorus);
        else
        {
            chorus.setMix (p.chorus * 0.6f);
            chorus.process (ctx);
        }
    }

    // ---- delay: digital ping-pong or tape, plus automatic throws ----------------------
    const float throwDecay = std::exp (-1.0f / (float) (60.0 / juce::jlimit (20.0, 999.0, tr.bpm) * 1.5 * sr));
    const float wet = juce::jmax (dlMix, throwEnv > 0.001f ? throwAmount * 0.7f : 0.0f);
    if (wet > 0.001f || throwEnv > 0.001f)
    {
        const int dlen = delayBuf.getNumSamples();
        const double secs = syncBeats[juce::jlimit (0, 12, p.delayTime)] * 60.0 / juce::jlimit (20.0, 999.0, tr.bpm);
        const float dsamp = (float) juce::jlimit (2.0, (double) dlen - 4.0, secs * sr);
        auto* dl = delayBuf.getWritePointer (0);
        auto* dr = delayBuf.getWritePointer (1);
        const bool tape = p.delayMode == 1;
        const float glp = std::tan (juce::MathConstants<float>::pi * (tape ? 2800.0f : 4500.0f) / (float) sr);
        const float ghp = std::tan (juce::MathConstants<float>::pi * 250.0f / (float) sr);
        const float baseIn = wet > 0.0f ? dlMix / wet : 0.0f;
        for (int i = 0; i < n; ++i)
        {
            float d = dsamp;
            if (tape)
            {   // wow & flutter
                tapePhase += 1.0f / (float) sr;
                if (tapePhase > 1000.0f) tapePhase -= 1000.0f;
                d += (float) sr * (0.0012f * std::sin (juce::MathConstants<float>::twoPi * 0.45f * tapePhase)
                                 + 0.0002f * std::sin (juce::MathConstants<float>::twoPi * 6.1f * tapePhase));
            }
            if (delayWrite < 0 || delayWrite >= dlen) delayWrite = 0;
            float rp = (float) delayWrite - d; if (rp < 0) rp += (float) dlen;
            if (rp >= (float) (dlen - 1)) rp = 0.0f;
            const int i0 = (int) rp; const float f = rp - (float) i0; const int i1 = (i0 + 1) % dlen;
            const float yl = dl[i0] + f * (dl[i1] - dl[i0]);
            const float yr = dr[i0] + f * (dr[i1] - dr[i0]);
            float fl = delayHpL.process (delayLpL.process (yr, glp, 1.2f).lp, ghp, 1.2f).hp;
            float fr = delayHpR.process (delayLpR.process (yl, glp, 1.2f).lp, ghp, 1.2f).hp;
            if (tape) { fl = fastTanh (fl * 1.3f) * 0.8f; fr = fastTanh (fr * 1.3f) * 0.8f; }
            const float inGain = juce::jmin (1.0f, baseIn + throwEnv);
            throwEnv *= throwDecay;
            const float fb = juce::jmax (dlFb, throwEnv > 0.01f ? 0.5f : 0.0f);
            dl[delayWrite] = 0.5f * (l[i] + r[i]) * inGain + fl * fb;
            dr[delayWrite] = fr * fb;
            if (++delayWrite >= dlen) delayWrite = 0;
            l[i] += yl * wet;
            r[i] += yr * wet;
        }
    }

    if (rvMix > 0.001f)
        for (int i = 0; i < n; ++i) hall.process (l[i], r[i], rvMix * 0.9f, p.reverbSize);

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
        auto soft = [] (float x) { return std::abs (x) < 0.9f ? x : std::copysign (0.9f + 0.1f * fastTanh ((std::abs (x) - 0.9f) * 10.0f), x); };
        l[i] = soft (a); r[i] = soft (b);
    }
}
} // namespace ns
