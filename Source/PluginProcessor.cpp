#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ns;

NachtschichtProcessor::NachtschichtProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NACHTSCHICHT", createLayout())
{
    loadFavourites();

    // start with the "Help" pluck and a fixed first melody so the first open sounds good
    const auto& lib = presetLibrary();
    int start = 0;
    for (size_t i = 0; i < lib.size(); ++i) if (lib[i].name == "Help Pluck") start = (int) i;
    loadPreset (start, false);
    juce::Random seeded (20261212);
    setPattern (std::make_shared<Pattern> (generator.generate (genOptions(), nullptr, seeded)));
}

bool NachtschichtProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void NachtschichtProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    blockSize = samplesPerBlock;
    engine.prepare (sampleRate, samplesPerBlock);
}

Role NachtschichtProcessor::effectiveRole() const
{
    const int r = (int) apvts.getRawParameterValue ("role")->load();
    if (r > 0) return (Role) r;
    return presetLibrary()[(size_t) presetIndex].role;
}

std::shared_ptr<const Pattern> NachtschichtProcessor::getPattern() const
{
    const juce::SpinLock::ScopedLockType sl (patternLock);
    return pattern;
}

void NachtschichtProcessor::setPattern (std::shared_ptr<const Pattern> p)
{
    {
        const juce::SpinLock::ScopedLockType sl (patternLock);
        pattern = std::move (p);
    }
    ++patternVersion;
}

void NachtschichtProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    Transport tr;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) tr.bpm = *b;
            tr.playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) tr.ppq = *q;
        }
    lastBpm = tr.bpm;

    // Own running clock: FL Studio loops short patterns (often 1 bar), which would
    // restart our melody every bar. We start in sync with the host's bar and then
    // count on by ourselves, so all 8 bars always play through.
    const bool hostPlaying = tr.playing;
    const bool running = hostPlaying || preview.load();
    tr.forced = preview.load();
    if (running)
    {
        if (! wasRunning || (hostPlaying && ! hostIsPlaying.load()))
            internalPpq = hostPlaying ? std::fmod (juce::jmax (0.0, tr.ppq), 4.0) : 0.0;
        tr.playing = true;
        tr.ppq = internalPpq;
        internalPpq += buffer.getNumSamples() * tr.bpm / 60.0 / sr;
        if (internalPpq >= 1.0e6) internalPpq = std::fmod (internalPpq, patternBeats);
    }
    wasRunning = running;
    hostIsPlaying = hostPlaying;

    std::shared_ptr<const Pattern> pat;
    {
        const juce::SpinLock::ScopedTryLockType sl (patternLock);
        if (sl.isLocked()) pat = pattern;
    }

    engine.process (buffer, midi, tr, readSound (apvts), readGen (apvts), pat.get(), effectiveRole());
    uiStep = engine.currentStep.load();
    waitingForNote = engine.waitingForNote.load();
}

// ---------------------------------------------------------------------------
void NachtschichtProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void NachtschichtProcessor::loadPreset (int index, bool regenerateIfRoleChanged)
{
    const auto& lib = presetLibrary();
    index = juce::jlimit (0, (int) lib.size() - 1, index);
    const Role before = effectiveRole();
    const int styleBefore = genOptions().style;
    const auto familiesBefore = genOptions().families;
    const auto& pr = lib[(size_t) index];

    for (auto& id : soundParamIds())
    {
        auto* p = apvts.getParameter (id);
        if (p == nullptr) continue;
        auto it = pr.values.find (id);
        const float norm = it != pr.values.end() ? p->convertTo0to1 (it->second) : p->getDefaultValue();
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }
    for (auto id : { "mDark", "mGrit", "mSpace", "mMove" }) setParam (id, 0.0f);
    presetIndex = index;

    // a bass sound needs a bassline, a pad needs chords: re-create the melody when the role changes
    if (regenerateIfRoleChanged && (effectiveRole() != before || genOptions().style != styleBefore || genOptions().families != familiesBefore))
    {
        auto prev = getPattern();
        setPattern (std::make_shared<Pattern> (generator.generate (genOptions(), nullptr, rng)));
    }
    ++patternVersion;
}

void NachtschichtProcessor::randomPreset (const juce::String& category)
{
    const auto& lib = presetLibrary();
    juce::Array<int> c;
    for (size_t i = 0; i < lib.size(); ++i)
        if (category.isEmpty() || lib[i].category == category || (category == "Tech House" && lib[i].curated)) c.add ((int) i);
    if (! c.isEmpty()) { pushHistory(); loadPreset (c[rng.nextInt (c.size())]); }
}

Generator::Options NachtschichtProcessor::genOptions() const
{
    Generator::Options o;
    o.role = effectiveRole();
    o.scale = (int) apvts.getRawParameterValue ("scale")->load();
    o.groove = (int) apvts.getRawParameterValue ("groove")->load();
    o.density = apvts.getRawParameterValue ("density")->load();
    o.lockRhythm = apvts.getRawParameterValue ("lockRhythm")->load() > 0.5f;
    o.lockNotes = apvts.getRawParameterValue ("lockNotes")->load() > 0.5f;
    o.form = (int) apvts.getRawParameterValue ("form")->load();
    o.chords = (int) apvts.getRawParameterValue ("chords")->load();
    o.arc = apvts.getRawParameterValue ("arc")->load();
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    const float aS = raw ("aS"), aD = raw ("aD"), aR = raw ("aR"), aA = raw ("aA");
    o.ring = (aS > 0.35f || aA > 0.3f) ? 2.0f : aD + aR * 0.3f;
    const bool mono = raw ("polyMode") > 0.5f;
    o.glide = (int) raw ("polyMode") == 2 || (mono && raw ("glide") > 0.02f);
    o.acid = raw ("reso") > 0.6f && (o.glide || (int) raw ("filterType") == 5);
    const auto& lib = presetLibrary();
    const int pi = getPresetIndex();
    if (pi >= 0 && pi < (int) lib.size() && lib[(size_t) pi].role == o.role) { o.style = lib[(size_t) pi].style; o.families = lib[(size_t) pi].families; }
    return o;
}

void NachtschichtProcessor::pushHistory()
{
    history.push_back ({ getPattern(),
                         (int) apvts.getRawParameterValue ("key")->load(),
                         (int) apvts.getRawParameterValue ("scale")->load(),
                         presetIndex });
    if (history.size() > 64) history.erase (history.begin());
}

void NachtschichtProcessor::dice()
{
    pushHistory();
    const bool lockSound = apvts.getRawParameterValue ("lockSound")->load() > 0.5f;
    const bool lockKey   = apvts.getRawParameterValue ("lockKey")->load() > 0.5f;

    if (! lockSound)
    {
        // another sound with the same musical role, so the melody still fits
        const auto& lib = presetLibrary();
        const Role role = effectiveRole();
        juce::Array<int> same;
        for (size_t i = 0; i < lib.size(); ++i)
            if (lib[i].role == role && (int) i != presetIndex) same.add ((int) i);
        if (! same.isEmpty()) loadPreset (same[rng.nextInt (same.size())], false);
    }

    if (! lockKey && rng.nextFloat() < 0.5f)
    {
        // move only to closely related keys (fourth / fifth) and stay in dark scales
        const int key = (int) apvts.getRawParameterValue ("key")->load();
        static const int moves[] { 5, 7, -5, -7 };   // fourth / fifth: always sounds related
        setParam ("key", (float) (((key + moves[rng.nextInt (4)]) % 12 + 12) % 12));
        if (rng.nextFloat() < 0.3f)
        {
            static const int dark[] { 0, 1, 2, 4 };
            setParam ("scale", (float) dark[rng.nextInt (4)]);
        }
    }

    auto prev = getPattern();
    setPattern (std::make_shared<Pattern> (generator.generate (genOptions(), prev.get(), rng)));
}

void NachtschichtProcessor::mutate()
{
    pushHistory();
    auto prev = getPattern();
    if (prev == nullptr) { dice(); return; }
    setPattern (std::make_shared<Pattern> (generator.mutate (*prev, genOptions(), rng)));
}

bool NachtschichtProcessor::undo()
{
    if (history.empty()) return false;
    auto h = history.back();
    history.pop_back();
    if (h.preset != presetIndex) loadPreset (h.preset, false);
    setParam ("key", (float) h.key);
    setParam ("scale", (float) h.scale);
    setPattern (h.pattern);
    return true;
}

// ---------------------------------------------------------------------------
juce::File NachtschichtProcessor::exportDir() const
{
    auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Nachtschicht");
    d.createDirectory();
    return d;
}

static juce::String safeName (juce::String s) { return s.replaceCharacters (" /\\:&", "_____"); }

juce::File NachtschichtProcessor::exportMidi()
{
    auto pat = getPattern();
    const auto g = readGen (apvts);
    const auto role = effectiveRole();
    const int tpq = 960;

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / lastBpm.load())), 0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);
    if (pat != nullptr)
    {
        float swing = g.swing + (g.groove == 1 ? 0.08f : g.groove == 2 ? 0.16f : 0.0f);
        const double swingTicks = juce::jlimit (0.0f, 0.75f, swing) * 0.125 * tpq;
        for (auto& n : pat->notes)
        {
            const int pitch = notePitch (n, role, g.key, g.scale, g.octave, 0);
            const double on = n.step * tpq / 4.0 + ((n.step % 2) ? swingTicks : 0.0);
            const double off = on + n.length * tpq / 4.0 * (n.slide ? 1.0 : 0.9);
            const auto vel = (juce::uint8) juce::jlimit (1, 127, (int) (n.velocity * (n.accent ? 127.0f : 110.0f)));
            seq.addEvent (juce::MidiMessage::noteOn (1, pitch, vel), on);
            seq.addEvent (juce::MidiMessage::noteOff (1, pitch), off);
        }
    }
    seq.updateMatchedPairs();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);

    auto f = exportDir().getChildFile ("Nachtschicht_" + safeName (presetLibrary()[(size_t) presetIndex].name) + "_"
                                       + keyNames[g.key].replace ("#", "s") + ".mid");
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.openedOk()) mf.writeTo (os);
    return f;
}

juce::File NachtschichtProcessor::renderWav()
{
    const double rate = sr > 0 ? sr : 44100.0;
    const int block = 512;
    const double bpm = lastBpm.load();
    const auto g = readGen (apvts);
    const auto snd = readSound (apvts);
    auto pat = getPattern();

    ns::Engine off;
    off.prepare (rate, block);

    const double beats = patternBeats;
    const int patternSamples = (int) std::ceil (beats * 60.0 / bpm * rate);
    const int tailSamples = (int) (rate * 2.5);
    juce::AudioBuffer<float> result (2, patternSamples + tailSamples);
    result.clear();

    juce::AudioBuffer<float> tmp (2, block);
    juce::MidiBuffer noMidi;
    ns::GenParams gp = g;
    gp.on = true;

    for (int pos = 0; pos < result.getNumSamples(); pos += block)
    {
        const int n = juce::jmin (block, result.getNumSamples() - pos);
        tmp.setSize (2, n, false, false, true);
        Transport tr;
        tr.bpm = bpm;
        tr.ppq = pos * bpm / 60.0 / rate;
        tr.playing = pos < patternSamples;
        tr.forced = tr.playing;
        off.process (tmp, noMidi, tr, snd, gp, pat.get(), effectiveRole());
        for (int c = 0; c < 2; ++c) result.copyFrom (c, pos, tmp, c, 0, n);
    }

    auto f = exportDir().getChildFile ("Nachtschicht_" + safeName (presetLibrary()[(size_t) presetIndex].name) + "_"
                                       + keyNames[g.key].replace ("#", "s") + "_" + juce::String (juce::roundToInt (bpm)) + "bpm.wav");
    f.deleteFile();
    juce::WavAudioFormat wav;
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream().release()))
    {
        if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), rate, 2, 24, {}, 0)))
        {
            os.release();   // the writer owns the stream now
            writer->writeFromAudioSampleBuffer (result, 0, result.getNumSamples());
        }
    }
    return f;
}

// ---------------------------------------------------------------------------
void NachtschichtProcessor::loadFavourites()
{
    auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Nachtschicht/favoriten.txt");
    favourites.clear();
    if (f.existsAsFile()) favourites.addLines (f.loadFileAsString());
    favourites.removeEmptyStrings();
}

void NachtschichtProcessor::saveFavourites()
{
    auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Nachtschicht/favoriten.txt");
    f.getParentDirectory().createDirectory();
    f.replaceWithText (favourites.joinIntoString ("\n"));
}

void NachtschichtProcessor::toggleFavourite (int index)
{
    const auto& name = presetLibrary()[(size_t) index].name;
    if (favourites.contains (name)) favourites.removeString (name);
    else favourites.add (name);
    saveFavourites();
}

void NachtschichtProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", presetLibrary()[(size_t) presetIndex].name, nullptr);
    state.removeChild (state.getChildWithName ("PATTERN"), nullptr);
    if (auto p = getPattern()) state.appendChild (patternToTree (*p), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void NachtschichtProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.hasType (apvts.state.getType())) return;

        const auto presetName = state.getProperty ("preset").toString();
        const auto& lib = presetLibrary();
        for (size_t i = 0; i < lib.size(); ++i) if (lib[i].name == presetName) presetIndex = (int) i;

        auto pt = state.getChildWithName ("PATTERN");
        if (pt.isValid()) setPattern (std::make_shared<Pattern> (patternFromTree (pt)));
        state.removeChild (pt, nullptr);
        apvts.replaceState (state);
        history.clear();
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NachtschichtProcessor(); }
