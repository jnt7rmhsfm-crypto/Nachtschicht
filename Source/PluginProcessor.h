#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "Engine.h"
#include "Generator.h"
#include "Presets.h"

class NachtschichtProcessor : public juce::AudioProcessor
{
public:
    NachtschichtProcessor();
    ~NachtschichtProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Nachtschicht"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- actions used by the editor (message thread) ----
    void dice();
    void mutate();
    bool undo();
    void loadPreset (int index, bool regenerateIfRoleChanged = true);
    void randomPreset (const juce::String& category);
    int  getPresetIndex() const { return presetIndex; }
    ns::Role effectiveRole() const;
    std::shared_ptr<const ns::Pattern> getPattern() const;

    juce::File exportMidi();
    juce::File renderWav();

    bool isFavourite (int index) const { return favourites.contains (ns::presetLibrary()[(size_t) index].name); }
    void toggleFavourite (int index);
    const juce::StringArray& getFavourites() const { return favourites; }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<bool> preview { false };
    bool expertView = false;     // editor: simple page (default) or every parameter
    std::atomic<double> lastBpm { 124.0 };
    std::atomic<int> uiStep { -1 };
    std::atomic<int> patternVersion { 0 };
    std::atomic<bool> hostIsPlaying { false };
    std::atomic<bool> waitingForNote { false };

private:
    struct HistoryEntry { std::shared_ptr<const ns::Pattern> pattern; int key, scale, preset; };

    void setParam (const juce::String& id, float realValue);
    void setPattern (std::shared_ptr<const ns::Pattern>);
    void pushHistory();
    ns::Generator::Options genOptions() const;
    juce::File exportDir() const;
    void loadFavourites();
    void saveFavourites();

    ns::Engine engine;
    ns::Generator generator;
    juce::Random rng;

    mutable juce::SpinLock patternLock;
    std::shared_ptr<const ns::Pattern> pattern;
    std::vector<HistoryEntry> history;
    int presetIndex = 0;
    juce::StringArray favourites;

    double internalPpq = 0.0;
    bool wasRunning = false;
    double sr = 44100.0;
    int blockSize = 512;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NachtschichtProcessor)
};
