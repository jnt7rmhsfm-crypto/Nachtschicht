#pragma once
#include <juce_dsp/juce_dsp.h>
#include "Voice.h"
#include "Pattern.h"

namespace ns
{
struct Transport
{
    bool   playing = false;
    double ppq = 0.0;      // position in quarter notes at block start
    double bpm = 124.0;
};

/** Complete sound engine: voices, step sequencer, effects.
    Used both live in the plugin and offline for the WAV export. */
class Engine
{
public:
    void prepare (double sampleRate, int maxBlock);
    void reset();

    /** pattern may be null. midi holds incoming MIDI for this block. */
    void process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const Transport&,
                  const SoundParams&, const GenParams&, const Pattern* pattern, Role role);

    std::atomic<int> currentStep { -1 };
    std::atomic<int> transpose { 0 };

private:
    struct Event { int offset; bool on; int note; float vel; bool accent; bool slide; };

    void noteOn (int note, float vel, bool accent, bool slide, const SoundParams&);
    void noteOff (int note, const SoundParams&);
    void allNotesOff();
    void addEvent (const Event&);
    void renderVoices (float* l, float* r, int n, const SoundParams&, const ModState&);
    void processFx (juce::AudioBuffer<float>&, const SoundParams&, const Transport&, double ppqStart, double ppqPerSample);

    double sr = 44100.0;
    std::array<Voice, 12> voices;
    std::vector<Event> events;
    juce::uint64 ageCounter = 0;
    std::vector<int> heldNotes;   // mono note stack

    // sequencer
    struct PendingOff { double ppq; int note; };
    std::vector<PendingOff> pendingOffs;
    bool seqWasRunning = false;
    double expectedPpq = -1.0;
    std::vector<int> transposeKeys;

    // lfo
    juce::Random rng;
    float shValue = 0; int lastShCycle = -1;

    // fx
    juce::AudioBuffer<float> scratch, delayBuf;
    int delayWrite = 0;
    SVF delayLpL, delayLpR, delayHpL, delayHpR;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    float crushHoldL = 0, crushHoldR = 0; int crushCounter = 0;
    juce::SmoothedValue<float> pumpGain { 1.0f };
};
} // namespace ns
