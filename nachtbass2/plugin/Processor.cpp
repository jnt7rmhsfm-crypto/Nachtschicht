#include "Panel.h"
#include "MidiFile.h"
#include "Patches.h"
#include "TestPattern.h"

using namespace juce;
using nb2::Params;

namespace
{
constexpr int stateVersion = 2;       // 1: phase 0, without grooves

/** One row per sound parameter: ID, name, range, default, skew centre (0 = linear), unit and where it goes. */
struct Row { const char* id; const char* name; float lo, hi, def, centre; const char* unit; float Params::* target; };
const Row rows[] {
    { "sub",        "Sub",              0, 1, 0.90f, 0, "%", &Params::sub },
    { "bite",       "Bite",             0, 1, 0.80f, 0, "%", &Params::biss },
    { "cutoff",     "Cutoff",           0, 1, 0.50f, 0, "%", &Params::cutoff },
    { "drive",      "Drive",            0, 1, 0.70f, 0, "%", &Params::drive },
    { "pump",       "Pump",             0, 1, 0.60f, 0, "%", &Params::pump },
    { "dynamics",   "Dynamics",         0, 1, 1.00f, 0, "%", &Params::dynamics },
    { "reso",       "Resonance",        0, 1, 0.25f, 0, "%", &Params::reso },
    { "fBase",      "Filter Base",      40, 2000, 160, 300, "Hz", &Params::fBase },
    { "fEnv",       "Filter Envelope",  0, 1, 0.65f, 0, "%", &Params::fEnv },
    { "fDecay",     "Filter Decay",     0.02f, 2, 0.13f, 0.3f, "s", &Params::fDecay },
    { "velFilter",  "Velocity > Filter", 0, 1, 0.50f, 0, "%", &Params::velFilter },
    { "keyTrack",   "Key Tracking",     0, 1, 0.40f, 0, "%", &Params::keyTrack },
    { "aDecay",     "Amp Decay",        0.05f, 4, 0.28f, 0.6f, "s", &Params::aDecay },
    { "aSustain",   "Amp Sustain",      0, 1, 0.35f, 0, "%", &Params::aSustain },
    { "aRelease",   "Amp Release",      0.005f, 0.5f, 0.03f, 0.06f, "s", &Params::aRelease },
    { "glide",      "Glide",            0, 0.3f, 0.05f, 0.06f, "s", &Params::glide },
    { "wave",       "Saw > Square",     0, 1, 0.35f, 0, "%", &Params::wave },
    { "detune",     "Detune",           0, 1, 0.30f, 0, "%", &Params::detune },
    { "punch",      "Punch",            0, 1, 0.30f, 0, "%", &Params::punch },
    { "drift",      "Drift",            0, 1, 0.10f, 0, "%", &Params::drift },
    { "subWarm",    "Sub Warmth",       0, 1, 0.50f, 0, "%", &Params::subWarm },
    { "colour",     "Colour",           0, 1, 0.30f, 0, "%", &Params::farbe },
    { "pitchEnv",   "Pitch Envelope",   -24, 24, 7, 0, "st", &Params::pitchEnv },
    { "pitchDecay", "Pitch Decay",      0.005f, 0.5f, 0.025f, 0.06f, "s", &Params::pitchDecay },
    { "chorus",     "Chorus",           0, 1, 0, 0, "%", &Params::chorus },
    { "dirt",       "Dirt",             0, 1, 0.38f, 0, "%", &Params::dreck },
    { "biteHp",     "Bite Low Cut",     20, 300, 55, 100, "Hz", &Params::bissHp },
    { "pumpLen",    "Pump Length",      0.1f, 0.9f, 0.40f, 0, "beat", &Params::pumpLen },
    { "volume",     "Volume",           -24, 6, -3, 0, "dB", &Params::volumeDb },
};
constexpr const char* choiceIds[] { "model", "filterType", "biteOct" };

AudioProcessorValueTreeState::ParameterLayout layout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    const auto choice = [&] (const char* id, const char* name, StringArray items, int def) { v.push_back (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    choice ("mode", "Mode", { "Test Pattern", "MIDI" }, 0);
    choice ("start", "Start", { "Held Note", "Song Playback" }, 1);
    choice ("follow", "Position", { "Free Running", "Follow Song" }, 1);
    choice ("key", "Key", { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 9);
    for (auto& r : rows)
    {
        NormalisableRange<float> range (r.lo, r.hi);
        if (r.centre > 0) range.setSkewForCentre (r.centre);
        const bool percent = String (r.unit) == "%"; const String unit = r.unit;
        v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { r.id, 1 }, r.name, range, r.def, AudioParameterFloatAttributes()
            .withStringFromValueFunction ([percent, unit] (float x, int) { return percent ? String (roundToInt (x * 100)) + " %" : String (x, std::abs (x) < 10 ? 2 : 0) + " " + unit; })
            .withValueFromStringFunction ([percent] (const String& t) { return t.getFloatValue() / (percent ? 100.0f : 1.0f); })));
    }
    choice ("model", "Oscillator", { "Saw/Square", "Pulse", "Ring", "Sync", "FM", "Detuned Saws", "Organ" }, 0);
    choice ("filterType", "Filter", { "Ladder", "Cascade", "Bite", "SEM", "Bandpass", "Acid" }, 1);
    choice ("biteOct", "Bite Octave", { "-1", "0", "+1" }, 1);
    v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "swing", 1 }, "Swing", NormalisableRange<float> (0, 0.66f), 0.0f));
    // new with 0.2, always at the end: the order of the old ones stays
    v.push_back (std::make_unique<AudioParameterBool> (ParameterID { "grooves", 1 }, "Generator", true));
    choice ("family", "Groove", { "Offbeat Anchor", "Ghost Roller", "Late Push", "One Gap" }, 0);
    choice ("sound", "Sound", { "Tight Punch", "Dirty Groove", "Organ / Pluck" }, 0);
    choice ("part", "Part", { "Arrangement", "A Main", "B Response", "C Variation", "D Fill" }, 0);
    choice ("scale", "Scale", { "Minor", "Major" }, 0);
    v.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "accents", 1 }, "Accents", NormalisableRange<float> (-24, 6), 0.0f, AudioParameterFloatAttributes()
        .withStringFromValueFunction ([] (float x, int) { return x <= -23.9f ? String ("Off") : String (x, 1) + " dB"; })
        .withValueFromStringFunction ([] (const String& t) { return t == "Off" ? -24.0f : t.getFloatValue(); })));
    return { v.begin(), v.end() };
}

} // namespace

StudioProcessor::StudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "NACHTBASS_STUDIO", layout())
{
    for (auto& r : rows) raw.push_back (apvts.getRawParameterValue (r.id));
    for (auto* id : choiceIds) raw.push_back (apvts.getRawParameterValue (id));
    mode = apvts.getRawParameterValue ("mode"); start = apvts.getRawParameterValue ("start"); key = apvts.getRawParameterValue ("key");
    follow = apvts.getRawParameterValue ("follow"); swing = apvts.getRawParameterValue ("swing");
    grooves = apvts.getRawParameterValue ("grooves"); family = apvts.getRawParameterValue ("family"); sound = apvts.getRawParameterValue ("sound"); part = apvts.getRawParameterValue ("part"); scale = apvts.getRawParameterValue ("scale");
    accents = apvts.getRawParameterValue ("accents"); cutoff = apvts.getRawParameterValue ("cutoff"); pump = apvts.getRawParameterValue ("pump"); volume = apvts.getRawParameterValue ("volume");
    nb2::patches();                          // built here, not on the audio thread
    rebuild (true); startTimerHz (30);
}

void StudioProcessor::rebuild (bool force)
{
    const ScopedLock sl (building);
    const std::array<int, 4> want { (int) grooves->load(), (int) family->load(), (int) part->load(), (int) scale->load() };
    if (! force && want == built) return;
    built = want;
    made = nb2::TechHouse::make ((uint64_t) currentSeed, want[1], want[3] == 0 ? 3 : 4);
    if (want[0] == 0) pattern = nb2::testPattern();
    else
    {
        pattern = want[2] == 0 ? nb2::arrange (made) : nb2::arrange (made, std::string (1, (char) ('A' + want[2] - 1)));
        for (auto& n : pattern.notes) n.micro += nb2::onTick (n, made.swing) - nb2::onTick (n, 0);      // the groove brings its own swing, the knob adds to it
    }
    engine.loops.publish (pattern);
}
nb2::Pattern StudioProcessor::shownPattern() const { const ScopedLock sl (building); return pattern; }
void StudioProcessor::setSeed (int64 s)
{
    s = jlimit ((int64) 1, (int64) 999999999, s); if (s == currentSeed) return;
    { const ScopedLock sl (building); past.push_back (currentSeed); if (past.size() > 100) past.erase (past.begin()); currentSeed = s; }
    rebuild (true); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}
void StudioProcessor::generate()
{
    auto s = currentSeed; const int f = (int) family->load(), third = scale->load() < 0.5f ? 3 : 4; const auto now = nb2::TechHouse::make ((uint64_t) s, f, third).roles;
    for (int i = 0; i < 50; ++i) { s = s % 999999999 + 1; if (nb2::TechHouse::make ((uint64_t) s, f, third).roles != now) break; }
    setSeed (s);
}
void StudioProcessor::stepBack()
{
    { const ScopedLock sl (building); if (past.empty()) return; currentSeed = past.back(); past.pop_back(); }
    rebuild (true); updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}
String StudioProcessor::fileName() const
{
    const auto shown = [this] (const char* id) { return apvts.getParameter (id)->getCurrentValueAsText(); };
    return File::createLegalFileName ("Nachtbass " + shown ("family") + " Seed " + String (currentSeed) + " " + shown ("part") + " " + shown ("key") + " " + shown ("scale"));
}
String StudioProcessor::description() const { const ScopedLock sl (building); return made.why.empty() ? String() : String (made.why[0]) + ".  " + "Form " + String (made.form) + ", two bars per letter"; }

void StudioProcessor::voices (Params& f, Params& a) const
{
    const auto& s = nb2::patches()[(size_t) jlimit (0, 2, (int) sound->load())];
    f = s.foundation; a = s.accent; const float ducking = pump->load() / 0.6f;       // 60 % = as the sound was made
    for (auto* p : { &f, &a }) { p->cutoff = cutoff->load(); p->pump = jmin (1.0f, p->pump * ducking); p->volumeDb = volume->load(); }
    const float level = accents->load(); a.trimDb += level <= -23.9f ? -200.0f : level;
}

bool StudioProcessor::writeMidi (const File& file) const
{
    const auto m = nb2::midiFileLayers (shownPattern(), (int) key->load(), hostBpm.load(), userSwing());
    return file.replaceWithData (m.data(), m.size());
}

bool StudioProcessor::writeWav (const File& file) const
{
    const auto p = shownPattern(); const double rate = 48000, bpm = hostBpm.load(); const int n = roundToInt (p.bars * 240 / bpm * rate), block = 256;
    auto e = std::make_unique<nb2::Engine>(); e->prepare (rate); e->loops.publish (p); Params f, a; voices (f, a);
    AudioBuffer<float> b (2, 2 * n + block);
    for (int pos = 0; pos < 2 * n; pos += block)
        e->process (b.getWritePointer (0, pos), b.getWritePointer (1, pos), block, f, { pos * bpm / 60 / rate, bpm, true }, nullptr, 0, nb2::Mode::Pattern, nb2::Start::Transport, (int) key->load(), userSwing(), &a);
    file.deleteFile(); auto out = file.createOutputStream(); if (out == nullptr) return false;
    std::unique_ptr<AudioFormatWriter> w (WavAudioFormat().createWriterFor (out.get(), rate, 2, 24, {}, 0)); if (w == nullptr) return false;
    out.release(); return w->writeFromAudioSampleBuffer (b, n, n);       // second lap: loops without a seam
}

void StudioProcessor::prepareToPlay (double sampleRate, int) { sr = sampleRate; engine.prepare (sampleRate); clock.reset(); rebuild(); }

void StudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;
    const bool groove = grooves->load() > 0.5f;
    Params p, second; if (groove) voices (p, second);
    size_t i = 0;
    if (! groove)
    {
        for (auto& r : rows) p.*(r.target) = raw[i++]->load (std::memory_order_relaxed);
        p.model = (int) raw[i++]->load(); p.filterType = (int) raw[i++]->load(); p.catchOct = (int) raw[i++]->load() - 1;
    }

    nb2::Transport t; t.bpm = 128;
    double host = 0;
    if (auto* head = getPlayHead()) if (auto pos = head->getPosition())
    {
        t.bpm = jlimit (20.0, 999.0, pos->getBpm().orFallback (128.0));
        t.running = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
        host = pos->getPpqPosition().orFallback (0.0);
    }
    hostBpm.store (t.bpm, std::memory_order_relaxed);
    hostPpq.store (t.running ? host : -1, std::memory_order_relaxed);
    t.ppq = clock.advance (follow->load() > 0.5f, t.running, host, n * t.bpm / 60.0 / sr);
    t.beats = clock.beats;
    t.running |= preview.load (std::memory_order_relaxed);

    int count = 0;
    for (const auto m : midi)
    {
        if (count == (int) events.size()) break;
        const auto msg = m.getMessage();
        if (msg.isNoteOnOrOff()) events[(size_t) count++] = { m.samplePosition, msg.isNoteOn(), msg.getNoteNumber(), msg.getFloatVelocity() };
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) events[(size_t) count++] = { m.samplePosition, false, -1, 0 };
    }
    midi.clear();
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), n, p, t, events.data(), count,
                    (nb2::Mode) (int) mode->load(), (nb2::Start) (int) start->load(), (int) key->load(), swing->load(), groove ? &second : nullptr);
}

AudioProcessorEditor* StudioProcessor::createEditor() { return new studio::Panel (*this); }

void StudioProcessor::getStateInformation (MemoryBlock& out)
{
    auto s = apvts.copyState();
    s.setProperty ("stateVersion", stateVersion, nullptr); s.setProperty ("seed", currentSeed, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, out);
}

void StudioProcessor::setStateInformation (const void* data, int size)
{
    // states of other plugins (also Nachtbass v4 and v5) have another name and are ignored
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    apvts.replaceState (ValueTree::fromXml (*xml));
    if (xml->getIntAttribute ("stateVersion", 1) < 2) { auto* g = apvts.getParameter ("grooves"); g->setValueNotifyingHost (0); }      // saved before the grooves: sounds as it did
    { const ScopedLock sl (building); past.clear(); currentSeed = jlimit ((int64) 1, (int64) 999999999, xml->getStringAttribute ("seed", "1").getLargeIntValue()); }
    rebuild (true);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StudioProcessor(); }
