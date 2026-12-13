#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "BassPresets.h"

class NachtbassProcessor : public juce::AudioProcessor
{
public:
    NachtbassProcessor();
    ~NachtbassProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Nachtbass"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return (int) nb::presets().size(); }
    int getCurrentProgram() override { return presetIndex.load(); }
    void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return nb::presets()[(size_t) juce::jlimit (0, getNumPrograms() - 1, i)].name; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- editor actions (message thread) ----
    void loadPreset (int index);
    void stepLine (int delta);
    juce::File exportMidi();
    juce::File renderWav();
    const nb::Pattern& currentPattern() const;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static juce::StringArray keyNames();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> presetIndex { 0 };
    std::atomic<bool> preview { false };
    std::atomic<int> uiStep { -1 };
    std::atomic<double> lastBpm { 125.0 };
    bool expertView = false;

private:
    nb::Params readParams() const;
    juce::File exportDir() const;
    juce::String fileStem() const;
    void setParam (const juce::String& id, float realValue);

    nb::Engine engine;
    std::vector<nb::Pattern> patterns;       // all lines, built once
    std::vector<nb::MidiEvent> midiEvents;

    double sr = 44100.0;
    double clockPpq = 0.0;
    bool hostWasPlaying = false, previewWas = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NachtbassProcessor)
};
