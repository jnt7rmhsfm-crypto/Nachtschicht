#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace nbui
{
namespace col
{
    const juce::Colour bg      { 0xff09090c };
    const juce::Colour panel   { 0xff121217 };
    const juce::Colour panelHi { 0xff1b1b22 };
    const juce::Colour line    { 0xff2a2a33 };
    const juce::Colour text    { 0xffd9d9e2 };
    const juce::Colour dim     { 0xff767684 };
    const juce::Colour accent  { 0xffff7a1a };   // orange: the bass sibling of NACHTSCHICHT
    const juce::Colour cold    { 0xffe8ecff };
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return juce::FontOptions (13.0f, juce::Font::bold); }
};

struct Knob : juce::Component
{
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label, bool big = false);
    void resized() override;
    juce::Slider slider;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    bool big;
};

struct Choice : juce::Component
{
    Choice (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& label);
    void resized() override;
    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
};

/** The 8 bars of the current bass line with a running light. */
class PatternView : public juce::Component
{
public:
    explicit PatternView (NachtbassProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void refresh();
private:
    NachtbassProcessor& proc;
    juce::Rectangle<int> stepArea (int s) const;     // the part that changes when the running light is at step s
    int step = -1, line = -1, mode = -1, start = -1; bool legacy = false;
};

/** A tile you drag into FL Studio; it creates the file when the drag starts. */
class DragTile : public juce::Component
{
public:
    DragTile (juce::String title, juce::String sub, std::function<juce::File()> make);
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
private:
    juce::String title, sub;
    std::function<juce::File()> make;
    bool dragging = false;
};
} // namespace nbui

class NachtbassEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit NachtbassEditor (NachtbassProcessor&);
    ~NachtbassEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPage();

    NachtbassProcessor& proc;
    nbui::LookAndFeel lnf;

    juce::ComboBox presetBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    juce::TextButton modePattern { "PATTERN" }, modeMidi { "MIDI SPIELEN" }, play { "PLAY" }, expert { "EXPERTE" };
    juce::TextButton prevLine { "<" }, nextLine { ">" };
    nbui::Choice line, key, model;
    nbui::PatternView patternView;
    nbui::Knob kSub, kBiss, kCutoff, kDrive, kPump;
    std::vector<std::unique_ptr<juce::Component>> expertItems;
    nbui::DragTile midiTile, wavTile;
    juce::Label hint;
    juce::TextButton newPatterns { "ALTE PATTERNS AUS DIESEM SONG - KLICK: NEUE LADEN" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NachtbassEditor)
};
