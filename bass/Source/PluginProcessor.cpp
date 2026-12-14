#include "PluginProcessor.h"
#include "PluginEditor.h"

using juce::ParameterID;

juce::StringArray NachtbassProcessor::keyNames()
{
    return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" };
}

juce::AudioProcessorValueTreeState::ParameterLayout NachtbassProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto pct = [&] (const char* id, const char* name, float def)
    {
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.0f, 1.0f), def,
                                                            AudioParameterFloatAttributes().withLabel ("%")
                                                                .withStringFromValueFunction ([] (float x, int) { return String (roundToInt (x * 100.0f)) + " %"; })));
    };
    auto ranged = [&] (const char* id, const char* name, float lo, float hi, float def, float centre, const char* unit)
    {
        NormalisableRange<float> r (lo, hi);
        if (centre > 0) r.setSkewForCentre (centre);
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto choice = [&] (const char* id, const char* name, StringArray items, int def)
    {
        v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };

    // the five big knobs. Cutoff is the one for FL automation clips: nothing inside the plugin ever moves it.
    pct ("sub", "Sub", 0.85f);
    pct ("biss", "Biss", 0.6f);
    pct ("cutoff", "Cutoff", 0.5f);
    pct ("drive", "Drive", 0.35f);
    pct ("pump", "Pump", 0.55f);

    StringArray lineNames;
    for (auto& l : nb::bassLines()) lineNames.add (l.name);
    choice ("mode", "Modus", { "Pattern", "MIDI spielen" }, 0);
    choice ("start", "Start", { "Note halten", "Transport" }, 0);
    choice ("key", "Tonart", keyNames(), 9);
    choice ("line", "Basslinie", lineNames, 0);
    v.push_back (std::make_unique<AudioParameterInt> (ParameterID { "octave", 1 }, "Oktave (MIDI)", -3, 3, 0));

    // expert
    pct ("reso", "Resonanz", 0.35f);
    ranged ("fBase", "Filter Basis", 60.0f, 1500.0f, 280.0f, 300.0f, "Hz");
    pct ("fEnv", "Filter Huellkurve", 0.45f);
    ranged ("fDecay", "Filter Decay", 0.02f, 2.0f, 0.22f, 0.3f, "s");
    pct ("velFilter", "Velocity > Filter", 0.5f);
    pct ("keyTrack", "Keytracking", 0.3f);
    ranged ("aDecay", "Amp Decay", 0.05f, 4.0f, 0.8f, 0.6f, "s");
    pct ("aSustain", "Amp Sustain", 0.85f);
    ranged ("aRelease", "Amp Release", 0.005f, 0.5f, 0.03f, 0.06f, "s");
    ranged ("glide", "Glide", 0.0f, 0.3f, 0.05f, 0.06f, "s");
    pct ("wave", "Saw > Square", 0.1f);
    pct ("detune", "Detune", 0.15f);
    pct ("punch", "Punch", 0.15f);
    pct ("drift", "Analog Drift", 0.3f);
    pct ("subWarm", "Sub Waerme", 0.25f);
    choice ("catchOct", "Biss Oktave", { "-1", "0", "+1" }, 1);
    choice ("subOct", "Sub Oktave", { "0", "-1" }, 0);
    choice ("model", "Charakter", { "Moog", "Juno", "MS-20", "Sync", "FM", "Reese" }, 0);
    choice ("filterType", "Filter Typ", { "Ladder", "Cascade", "Bite", "SEM", "Bandpass", "Acid" }, 0);
    pct ("farbe", "Farbe", 0.3f);
    ranged ("pitchEnv", "Pitch Huellkurve", -24.0f, 24.0f, 0.0f, 0.0f, "st");
    ranged ("pitchDecay", "Pitch Decay", 0.005f, 0.5f, 0.08f, 0.06f, "s");
    pct ("chorus", "Chorus", 0.0f);
    pct ("dreck", "Dreck", 0.0f);
    ranged ("bissHp", "Biss Low Cut", 30.0f, 300.0f, 110.0f, 100.0f, "Hz");
    ranged ("pumpLen", "Pump Laenge", 0.1f, 0.9f, 0.45f, 0.0f, "Beat");
    ranged ("swing", "Swing", 0.0f, 0.6f, 0.03f, 0.0f, "");
    ranged ("volume", "Volume", -24.0f, 6.0f, 0.0f, 0.0f, "dB");
    return { v.begin(), v.end() };
}

NachtbassProcessor::NachtbassProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "NACHTBASS", createLayout())
{
    for (auto& l : nb::bassLines()) patterns.push_back (nb::patternFromLine (l));
    midiEvents.reserve (512);
    loadPreset (0);
}

bool NachtbassProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void NachtbassProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
}

const nb::Pattern& NachtbassProcessor::currentPattern() const
{
    const int li = juce::jlimit (0, (int) patterns.size() - 1, (int) apvts.getRawParameterValue ("line")->load());
    return patterns[(size_t) li];
}

nb::Params NachtbassProcessor::readParams() const
{
    auto raw = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    nb::Params p;
    p.sub = raw ("sub"); p.biss = raw ("biss"); p.cutoff = raw ("cutoff"); p.drive = raw ("drive"); p.pump = raw ("pump");
    p.reso = raw ("reso"); p.fBase = raw ("fBase"); p.fEnv = raw ("fEnv"); p.fDecay = raw ("fDecay");
    p.velFilter = raw ("velFilter"); p.keyTrack = raw ("keyTrack");
    p.aDecay = raw ("aDecay"); p.aSustain = raw ("aSustain"); p.aRelease = raw ("aRelease");
    p.glide = raw ("glide"); p.wave = raw ("wave"); p.detune = raw ("detune"); p.punch = raw ("punch");
    p.drift = raw ("drift"); p.subWarm = raw ("subWarm");
    p.catchOct = (int) raw ("catchOct") - 1; p.subOct = -(int) raw ("subOct");
    p.model = (int) raw ("model"); p.filterType = (int) raw ("filterType"); p.farbe = raw ("farbe");
    p.pitchEnv = raw ("pitchEnv"); p.pitchDecay = raw ("pitchDecay"); p.chorus = raw ("chorus"); p.dreck = raw ("dreck"); p.bissHp = raw ("bissHp");
    p.pumpLen = raw ("pumpLen"); p.swing = raw ("swing"); p.volumeDb = raw ("volume");
    const auto& ps = nb::presets();
    p.trimDb = ps[(size_t) juce::jlimit (0, (int) ps.size() - 1, presetIndex.load())].p.trimDb;
    return p;
}

void NachtbassProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    double bpm = 125.0, hostPpq = 0.0;
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
        }
    lastBpm = bpm;

    // Own clock: synced to the song's 8-bar grid when FL starts, then counted on by us, so a
    // looping 1-bar pattern in FL still plays all 8 bars. Free-running while FL is stopped.
    if (hostPlaying && ! hostWasPlaying) clockPpq = std::fmod (juce::jmax (0.0, hostPpq), 32.0);
    hostWasPlaying = hostPlaying;
    const bool pv = preview.load();
    if (pv && ! previewWas) clockPpq = 0.0;
    previewWas = pv;

    midiEvents.clear();
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn()) midiEvents.push_back ({ meta.samplePosition, true, m.getNoteNumber(), m.getFloatVelocity() });
        else if (m.isNoteOff()) midiEvents.push_back ({ meta.samplePosition, false, m.getNoteNumber(), 0.0f });
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            for (int k = 0; k < 128; ++k) midiEvents.push_back ({ meta.samplePosition, false, k, 0.0f });
    }

    const int li = juce::jlimit (0, (int) patterns.size() - 1, (int) apvts.getRawParameterValue ("line")->load());
    engine.setPattern (&patterns[(size_t) li]);

    nb::Transport tr;
    tr.bpm = bpm;
    tr.ppq = clockPpq;
    tr.running = hostPlaying;

    const auto mode = (nb::Mode) (int) apvts.getRawParameterValue ("mode")->load();
    const auto start = (nb::Start) (int) apvts.getRawParameterValue ("start")->load();
    const int key = (int) apvts.getRawParameterValue ("key")->load();
    const int oct = (int) apvts.getRawParameterValue ("octave")->load();

    buffer.clear();
    auto* l = buffer.getWritePointer (0);
    auto* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : l;
    engine.process (l, r, n, readParams(), tr, midiEvents, mode, start, key, oct, pv);

    clockPpq += n * bpm / 60.0 / sr;
    if (clockPpq > 1.0e6) clockPpq = std::fmod (clockPpq, 32.0);
    uiStep = engine.currentStep;
    midi.clear();
}

// ---------------------------------------------------------------------------
void NachtbassProcessor::setParam (const juce::String& id, float realValue)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (realValue));
        p->endChangeGesture();
    }
}

void NachtbassProcessor::loadPreset (int index)
{
    const auto& ps = nb::presets();
    index = juce::jlimit (0, (int) ps.size() - 1, index);
    const auto& p = ps[(size_t) index].p;
    // Cutoff is deliberately NOT set here: it belongs to the automation.
    setParam ("sub", p.sub); setParam ("biss", p.biss); setParam ("drive", p.drive); setParam ("pump", p.pump);
    setParam ("reso", p.reso); setParam ("fBase", p.fBase); setParam ("fEnv", p.fEnv); setParam ("fDecay", p.fDecay);
    setParam ("velFilter", p.velFilter); setParam ("keyTrack", p.keyTrack);
    setParam ("aDecay", p.aDecay); setParam ("aSustain", p.aSustain); setParam ("aRelease", p.aRelease);
    setParam ("glide", p.glide); setParam ("wave", p.wave); setParam ("detune", p.detune); setParam ("punch", p.punch);
    setParam ("drift", p.drift); setParam ("subWarm", p.subWarm);
    setParam ("catchOct", (float) (p.catchOct + 1)); setParam ("subOct", (float) -p.subOct);
    setParam ("model", (float) p.model); setParam ("filterType", (float) p.filterType); setParam ("farbe", p.farbe);
    setParam ("pitchEnv", p.pitchEnv); setParam ("pitchDecay", p.pitchDecay); setParam ("chorus", p.chorus); setParam ("dreck", p.dreck); setParam ("bissHp", p.bissHp);
    setParam ("pumpLen", p.pumpLen); setParam ("swing", p.swing);
    setParam ("line", (float) ps[(size_t) index].line);
    presetIndex = index;
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

void NachtbassProcessor::stepLine (int delta)
{
    const int count = (int) nb::bassLines().size();
    const int li = (int) apvts.getRawParameterValue ("line")->load();
    setParam ("line", (float) (((li + delta) % count + count) % count));
}

// ---------------------------------------------------------------------------
juce::File NachtbassProcessor::exportDir() const
{
    auto d = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Nachtbass");
    d.createDirectory();
    return d;
}

juce::String NachtbassProcessor::fileStem() const
{
    const int key = (int) apvts.getRawParameterValue ("key")->load();
    const auto& lines = nb::bassLines();
    const int li = juce::jlimit (0, (int) lines.size() - 1, (int) apvts.getRawParameterValue ("line")->load());
    return ("Nachtbass_" + juce::String (lines[(size_t) li].name) + "_" + keyNames()[key].replace ("#", "s"))
               .replaceCharacters (" /\\:&", "_____");
}

static int rootFor (int key) { return 28 + ((key - 4 + 12) % 12); }   // E1 .. D#2

juce::File NachtbassProcessor::exportMidi()
{
    const auto& pat = currentPattern();
    const int key = (int) apvts.getRawParameterValue ("key")->load();
    const float swing = apvts.getRawParameterValue ("swing")->load();
    const int tpq = 960;

    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / lastBpm.load())), 0);
    seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);
    for (auto& n : pat.notes)
    {
        int pitch = rootFor (key) + n.semi;
        while (pitch < 26) pitch += 12;
        const double on = n.step * tpq / 4.0 + ((n.step & 1) ? swing * 0.125 * tpq : 0.0);
        const double len = n.length * tpq / 4.0;
        const double off = on + (n.slide ? len + tpq * 0.02 : len - std::min (0.035 * tpq, len * 0.18));
        const auto vel = (juce::uint8) juce::jlimit (1, 127, (int) std::round (n.velocity * 127.0f));
        seq.addEvent (juce::MidiMessage::noteOn (1, pitch, vel), on);
        seq.addEvent (juce::MidiMessage::noteOff (1, pitch), off);
    }
    seq.updateMatchedPairs();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote (tpq);
    mf.addTrack (seq);
    auto f = exportDir().getChildFile (fileStem() + ".mid");
    f.deleteFile();
    juce::FileOutputStream os (f);
    if (os.openedOk()) mf.writeTo (os);
    return f;
}

juce::File NachtbassProcessor::renderWav()
{
    const double rate = sr > 0 ? sr : 44100.0;
    const double bpm = lastBpm.load();
    const int block = 256;
    const int patternSamples = (int) std::ceil (32.0 * 60.0 / bpm * rate);
    const int total = patternSamples + (int) (rate * 0.5);

    nb::Engine off;
    off.prepare (rate);
    off.setPattern (&currentPattern());
    const auto params = readParams();
    const int key = (int) apvts.getRawParameterValue ("key")->load();

    juce::AudioBuffer<float> result (2, total);
    result.clear();
    std::vector<nb::MidiEvent> none;
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        nb::Transport tr;
        tr.bpm = bpm;
        tr.ppq = pos * bpm / 60.0 / rate;
        tr.running = pos < patternSamples;
        off.process (result.getWritePointer (0, pos), result.getWritePointer (1, pos), n, params, tr, none,
                     nb::Mode::Pattern, nb::Start::Transport, key, 0, false);
    }

    auto f = exportDir().getChildFile (fileStem() + "_" + juce::String (juce::roundToInt (bpm)) + "bpm.wav");
    f.deleteFile();
    juce::WavAudioFormat wav;
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream().release()))
        if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), rate, 2, 24, {}, 0)))
        {
            os.release();   // the writer owns the stream now
            writer->writeFromAudioSampleBuffer (result, 0, result.getNumSamples());
        }
    return f;
}

// ---------------------------------------------------------------------------
void NachtbassProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", juce::String (nb::presets()[(size_t) presetIndex.load()].name), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void NachtbassProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (! state.hasType (apvts.state.getType())) return;
        const auto name = state.getProperty ("preset").toString();
        const auto& ps = nb::presets();
        for (size_t i = 0; i < ps.size(); ++i) if (name == ps[i].name) presetIndex = (int) i;
        apvts.replaceState (state);
    }
}

juce::AudioProcessorEditor* NachtbassProcessor::createEditor() { return new NachtbassEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NachtbassProcessor(); }
