#include "Processor.h"
#include "TestPattern.h"

using namespace juce;
using nb2::Params;

namespace
{
constexpr int stateVersion = 1;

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
    choice ("start", "Start", { "Held Note", "Song Playback" }, 0);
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
    return { v.begin(), v.end() };
}

/** Phase 0 surface: every parameter and a status line. The Analog Studio design comes in its own phase. */
class TestPanel : public AudioProcessorEditor, private Timer
{
public:
    explicit TestPanel (StudioProcessor& p) : AudioProcessorEditor (p), proc (p), list (p)
    {
        addAndMakeVisible (list); addAndMakeVisible (title); addAndMakeVisible (status);
        title.setText ("NACHTBASS STUDIO   Phase 0 test build " JucePlugin_VersionString, dontSendNotification);
        title.setFont (FontOptions (17.0f, Font::bold)); title.setColour (Label::textColourId, Colour (0xff58d68d));
        status.setFont (FontOptions (Font::getDefaultMonospacedFontName(), 14.0f, Font::plain));
        setSize (680, 640); startTimerHz (20);
    }
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d2022)); }
    void resized() override { auto r = getLocalBounds(); title.setBounds (r.removeFromTop (34).reduced (8, 2)); status.setBounds (r.removeFromTop (28).reduced (8, 2)); list.setBounds (r); }
private:
    static String place (double beats) { const int s = (int) std::floor (beats * 4 + 1.0e-6); return String (s / 16 + 1) + "." + String (s / 4 % 4 + 1) + "." + String (s % 4 + 1); }
    void timerCallback() override
    {
        proc.engine.loops.collect();
        const double song = proc.hostPpq.load(); const int t = proc.engine.tick.load();
        status.setText ("Song " + (song < 0 ? String ("stopped") : place (song)) + "    Pattern " + (t < 0 ? String ("silent") : place ((double) t / nb2::ppqn))
                        + "    Jumps " + String (proc.clock.jumps.load()) + "    Host drift " + String (proc.clock.largestDrift.load() * 60000.0 / 128.0, 1) + " ms", dontSendNotification);
    }
    StudioProcessor& proc;
    GenericAudioProcessorEditor list;
    Label title, status;
};
} // namespace

StudioProcessor::StudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "NACHTBASS_STUDIO", layout())
{
    for (auto& r : rows) raw.push_back (apvts.getRawParameterValue (r.id));
    for (auto* id : choiceIds) raw.push_back (apvts.getRawParameterValue (id));
    mode = apvts.getRawParameterValue ("mode"); start = apvts.getRawParameterValue ("start"); key = apvts.getRawParameterValue ("key");
    follow = apvts.getRawParameterValue ("follow"); swing = apvts.getRawParameterValue ("swing");
    engine.loops.publish (nb2::testPattern());
}

void StudioProcessor::prepareToPlay (double sampleRate, int) { sr = sampleRate; engine.prepare (sampleRate); clock.reset(); }

void StudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (n == 0) return;
    Params p;
    size_t i = 0;
    for (auto& r : rows) p.*(r.target) = raw[i++]->load (std::memory_order_relaxed);
    p.model = (int) raw[i++]->load(); p.filterType = (int) raw[i++]->load(); p.catchOct = (int) raw[i++]->load() - 1;

    nb2::Transport t; t.bpm = 128;
    double host = 0;
    if (auto* head = getPlayHead()) if (auto pos = head->getPosition())
    {
        t.bpm = jlimit (20.0, 999.0, pos->getBpm().orFallback (128.0));
        t.running = pos->getIsPlaying() && pos->getPpqPosition().hasValue();
        host = pos->getPpqPosition().orFallback (0.0);
    }
    hostPpq.store (t.running ? host : -1, std::memory_order_relaxed);
    t.ppq = clock.advance (follow->load() > 0.5f, t.running, host, n * t.bpm / 60.0 / sr);
    t.beats = clock.beats;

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
                    (nb2::Mode) (int) mode->load(), (nb2::Start) (int) start->load(), (int) key->load(), swing->load());
}

AudioProcessorEditor* StudioProcessor::createEditor() { return new TestPanel (*this); }

void StudioProcessor::getStateInformation (MemoryBlock& out)
{
    auto s = apvts.copyState();
    s.setProperty ("stateVersion", stateVersion, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, out);
}

void StudioProcessor::setStateInformation (const void* data, int size)
{
    // states of other plugins (also Nachtbass v4 and v5) have another name and are ignored
    if (auto xml = getXmlFromBinary (data, size)) if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new StudioProcessor(); }
