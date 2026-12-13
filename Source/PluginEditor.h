#pragma once
#include "PluginProcessor.h"

namespace ui
{
namespace col
{
    const juce::Colour bg      { 0xff0b0b0e };
    const juce::Colour panel   { 0xff141419 };
    const juce::Colour panelHi { 0xff1d1d24 };
    const juce::Colour line    { 0xff2a2a33 };
    const juce::Colour text    { 0xffd9d9e2 };
    const juce::Colour dim     { 0xff7a7a88 };
    const juce::Colour accent  { 0xffff2d55 };
    const juce::Colour cold    { 0xffe8ecff };
}

class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::FontOptions (13.0f); }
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

struct Toggle : juce::Component
{
    Toggle (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& text);
    void resized() override { button.setBounds (getLocalBounds()); }
    juce::ToggleButton button;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
};

/** Shows the 8-bar pattern with a running light. */
class PatternView : public juce::Component
{
public:
    explicit PatternView (NachtschichtProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void refresh();
private:
    NachtschichtProcessor& proc;
    std::shared_ptr<const ns::Pattern> pattern;
    int step = -1;
    bool waiting = false;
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

/** Everything at the fixed design size 1180 x 720; the editor scales it. */
class MainView : public juce::Component, private juce::Timer
{
public:
    explicit MainView (NachtschichtProcessor&);
    ~MainView() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPresetList();
    void selectPresetInList();
    void stepPreset (int delta);
    void applyMode();

    NachtschichtProcessor& proc;
    LookAndFeel lnf;

    // header / browser
    juce::ComboBox category, presetBox;
    juce::TextEditor search;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, favBtn { "Fav" }, randBtn { "Zufall" };
    juce::TextButton previewBtn;
    juce::Array<int> listed;
    int shownPreset = -1;

    // generator
    juce::TextButton diceBtn, mutateBtn { "Mutieren" }, undoBtn { "Undo" };
    Toggle genOn, lockSound, lockKey, lockRhythm, lockNotes;
    Choice key, scale, groove, role;
    Choice form, harmony, trigger;
    Knob density, swing, octave, arc, candy;
    PatternView patternView;
    DragTile midiTile, wavTile;

    // sound
    juce::OwnedArray<juce::Component> soundControls;
    struct Section { juce::String title; juce::Rectangle<int> area; };
    struct Placed { juce::Component* comp; juce::Rectangle<int> area; int page; };
    std::vector<Section> sections[2];
    std::vector<Placed> layout;
    juce::TextButton pageBtn[2];
    int page = 0;
    void showPage (int p);

    // simple page: the few controls you actually need
    Knob sFilter, sDensity, sDrive, sSpace, sVolume;
    Choice sKey, sChords;
    juce::TextButton expertBtn;
    std::vector<juce::Component*> expertOnly, simpleOnly;

    int lastVersion = -1;
};
} // namespace ui

class NachtschichtEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit NachtschichtEditor (NachtschichtProcessor&);
    void resized() override;
private:
    ui::MainView view;
    static constexpr int baseW = 1180, baseH = 720;
};
