#pragma once
// Nachtbass Studio: Tech House grooves with two voices, or your MIDI. Old projects keep the phase 0 test pattern.
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "TechHouse.h"

class StudioProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    StudioProcessor();
    ~StudioProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    nb2::Engine engine;
    nb2::Clock clock;
    std::atomic<double> hostPpq { -1 };      // for the display, -1 = host stopped
    std::atomic<bool> preview { false };     // plays while the host is stopped, not saved

    // Message thread. The seed decides the notes, family, sound, key and part are parameters of their own.
    void generate();                         // next seed that gives another groove
    void setSeed (juce::int64);
    void stepBack();
    bool canStepBack() const { return ! past.empty(); }
    juce::int64 seed() const { return currentSeed; }
    nb2::Pattern shownPattern() const;       // what plays, swing of the groove already inside
    float userSwing() const { return swing->load(); }
    juce::String fileName() const, description() const;
    bool writeMidi (const juce::File&) const, writeWav (const juce::File&) const;
    void rebuild (bool force = false);

private:
    std::vector<std::atomic<float>*> raw;    // sound parameters, same order as the table in Processor.cpp
    void timerCallback() override { rebuild(); }
    /** Sound of both voices from the parameters. Audio thread and WAV export use the same one. */
    void voices (nb2::Params& foundation, nb2::Params& accent) const;
    std::atomic<float> *mode, *start, *key, *follow, *swing, *grooves, *family, *sound, *part, *scale, *accents, *cutoff, *pump, *volume;
    std::atomic<double> hostBpm { 126 };
    mutable juce::CriticalSection building;  // never taken by the audio thread
    juce::int64 currentSeed = 1; std::vector<juce::int64> past; std::array<int, 4> built { -1, -1, -1, -1 };
    nb2::Groove made; nb2::Pattern pattern;
    std::array<nb2::MidiEvent, 1024> events;
    double sr = 44100;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StudioProcessor)
};
