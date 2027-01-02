#pragma once
// Window of the prototype: groove, sound, part, big Generate, pattern view, a few controls, MIDI and WAV export.
// The finished Analog Studio design comes in its own phase, colours and layout already point there.
#include "Processor.h"

namespace studio
{
using namespace juce;
const Colour back (0xff17191b), plate (0xff222628), line (0xff34393c), text (0xffdfe5e2), dim (0xff8d9794), green (0xff58d68d), amber (0xffe5b057);

struct Look : LookAndFeel_V4
{
    Look()
    {
        setColour (TextButton::buttonColourId, plate); setColour (TextButton::buttonOnColourId, green); setColour (TextButton::textColourOffId, text); setColour (TextButton::textColourOnId, back);
        setColour (ComboBox::backgroundColourId, plate); setColour (ComboBox::outlineColourId, line); setColour (ComboBox::textColourId, text); setColour (ComboBox::arrowColourId, dim);
        setColour (PopupMenu::backgroundColourId, plate); setColour (PopupMenu::textColourId, text); setColour (PopupMenu::highlightedBackgroundColourId, green); setColour (PopupMenu::highlightedTextColourId, back);
        setColour (Slider::textBoxTextColourId, text); setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); setColour (Label::textColourId, dim);
        setColour (TextEditor::backgroundColourId, plate); setColour (TextEditor::textColourId, text); setColour (TextEditor::outlineColourId, line); setColour (TextEditor::focusedOutlineColourId, green);
    }
    void drawButtonBackground (Graphics& g, Button& b, const Colour& c, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (1); g.setColour (down ? c.darker (0.15f) : over ? c.brighter (0.08f) : c); g.fillRoundedRectangle (r, 5);
        g.setColour (b.getToggleState() ? green : line); g.drawRoundedRectangle (r, 5, 1);
    }
    Font getTextButtonFont (TextButton& b, int h) override { return FontOptions (b.getName() == "big" ? 24.0f : jmin (15.0f, (float) h * 0.5f), b.getName() == "big" ? Font::bold : Font::plain); }
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override
    {
        const auto r = Rectangle<int> (x, y, w, h).toFloat().reduced (6); const float d = jmin (r.getWidth(), r.getHeight()), angle = a0 + pos * (a1 - a0); const auto c = r.getCentre();
        Path track, arc; track.addCentredArc (c.x, c.y, d / 2, d / 2, 0, a0, a1, true); arc.addCentredArc (c.x, c.y, d / 2, d / 2, 0, a0, angle, true);
        g.setColour (line); g.strokePath (track, PathStrokeType (4)); g.setColour (green); g.strokePath (arc, PathStrokeType (4));
        g.setColour (plate.brighter (0.12f)); g.fillEllipse (Rectangle<float> (d - 14, d - 14).withCentre (c));
        g.setColour (text); g.drawLine ({ c.getPointOnCircumference (d * 0.16f, angle), c.getPointOnCircumference (d / 2 - 9, angle) }, 2.5f);
    }
};

/** One button per entry of a choice parameter. */
struct ChoiceRow : Component
{
    ChoiceRow (RangedAudioParameter& p, bool down) : vertical (down), link (p, [this] (float v) { for (int i = 0; i < buttons.size(); ++i) buttons[i]->setToggleState (i == roundToInt (v), dontSendNotification); })
    {
        for (auto& name : dynamic_cast<AudioParameterChoice&> (p).choices)
        {
            auto* b = buttons.add (new TextButton (name)); const int i = buttons.size() - 1; addAndMakeVisible (b);
            b->onClick = [this, i] { link.setValueAsCompleteGesture ((float) i); };
        }
        link.sendInitialUpdate();
    }
    void resized() override { auto r = getLocalBounds(); const int n = buttons.size(); for (int i = 0; i < n; ++i) buttons[i]->setBounds (vertical ? r.removeFromTop (r.getHeight() / (n - i)).reduced (0, 2) : r.removeFromLeft (r.getWidth() / (n - i)).reduced (2, 0)); }
    bool vertical; OwnedArray<TextButton> buttons; ParameterAttachment link;
};

struct Knob : Component
{
    Knob (AudioProcessorValueTreeState& s, const String& id, const String& name) : link (s, id, slider)
    {
        slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18); slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); slider.setColour (Slider::textBoxTextColourId, text); addAndMakeVisible (slider);
        if (id == "swing") { slider.textFromValueFunction = [] (double v) { return String (roundToInt (v * 100)) + " %"; }; slider.valueFromTextFunction = [] (const String& t) { return t.getDoubleValue() / 100; }; slider.updateText(); }
        label.setText (name, dontSendNotification); label.setJustificationType (Justification::centred); addAndMakeVisible (label);
    }
    void resized() override { auto r = getLocalBounds(); label.setBounds (r.removeFromTop (18)); slider.setBounds (r); }
    Slider slider; Label label; AudioProcessorValueTreeState::SliderAttachment link;
};

/** Both voices on one grid: green foundation, amber accents, height = tone, brightness = velocity. */
struct PatternView : Component
{
    explicit PatternView (StudioProcessor& p) : proc (p) {}
    void paint (Graphics& g) override
    {
        g.setColour (plate); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6);
        // eight bars per line, so that single notes stay readable
        const auto p = proc.shownPattern(); const int lines = p.bars > 8 ? 2 : 1, bars = p.bars / lines, span = bars * nb2::barTicks, now = proc.engine.tick.load(); const float swing = proc.userSwing();
        auto area = getLocalBounds().toFloat().reduced (10, 6); const float each = area.getHeight() / (float) lines;
        for (int row = 0; row < lines; ++row)
        {
            const auto r = area.removeFromTop (each).reduced (0, 3); const auto x = [&] (double t) { return r.getX() + r.getWidth() * (float) (t - row * span) / (float) span; };
            for (int beat = 0; beat <= bars * 4; ++beat) { g.setColour (beat % 4 == 0 ? dim.withAlpha (0.55f) : line); g.drawVerticalLine (roundToInt (x (row * span + beat * nb2::ppqn)), r.getY(), r.getBottom()); }
            const int low = -6, high = 20; const float h = r.getHeight() / (float) (high - low + 1);
            for (auto& n : p.notes)
            {
                if (n.start / span != row) continue;
                const float on = x (nb2::onTick (n, swing)), off = x (nb2::offTick (n, swing)), y = r.getBottom() - (float) (n.semi - low + 1) * h;
                g.setColour ((n.layer == 0 ? green : amber).withAlpha (0.3f + 0.7f * n.velocity)); g.fillRoundedRectangle (on, y - h, jmax (3.0f, off - on), h * 2.2f, 2);
            }
            if (now >= 0 && now / span == row) { g.setColour (text); g.fillRect (x (now) - 1, r.getY(), 2.0f, r.getHeight()); }
        }
    }
    StudioProcessor& proc;
};

struct DragMidi : TextButton
{
    explicit DragMidi (StudioProcessor& p) : TextButton ("Drag MIDI"), proc (p) {}
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6) return;
        const auto f = File::getSpecialLocation (File::tempDirectory).getChildFile (proc.fileName() + ".mid");
        if (proc.writeMidi (f)) { dragging = true; DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [] {}); }
    }
    void mouseUp (const MouseEvent& e) override { dragging = false; TextButton::mouseUp (e); }
    StudioProcessor& proc; bool dragging = false;
};

class Panel : public AudioProcessorEditor, public DragAndDropContainer, private Timer
{
public:
    explicit Panel (StudioProcessor& p) : AudioProcessorEditor (p), proc (p), all (p), view (p), drag (p),
        groove (*p.apvts.getParameter ("family"), true), sound (*p.apvts.getParameter ("sound"), true), part (*p.apvts.getParameter ("part"), false)
    {
        setLookAndFeel (&look);
        for (auto* c : std::initializer_list<Component*> { &groove, &sound, &part, &view, &generate, &backStep, &seed, &seedText, &drag, &saveMidi, &saveWav, &preview, &more, &key, &scale, &start, &status }) addAndMakeVisible (c);
        addChildComponent (all);
        generate.setName ("big"); generate.setColour (TextButton::buttonColourId, green); generate.setColour (TextButton::textColourOffId, back); generate.onClick = [this] { proc.generate(); refresh(); };
        backStep.onClick = [this] { proc.stepBack(); refresh(); };
        seedText.setText ("Seed", dontSendNotification); seedText.setJustificationType (Justification::centredRight);
        seed.setInputRestrictions (9, "0123456789"); seed.setJustification (Justification::centred); seed.onReturnKey = [this] { proc.setSeed (seed.getText().getLargeIntValue()); refresh(); giveAwayKeyboardFocus(); }; seed.onFocusLost = [this] { refresh(); };
        preview.setClickingTogglesState (true); preview.setToggleState (proc.preview.load(), dontSendNotification); preview.onClick = [this] { proc.preview = preview.getToggleState(); };
        saveMidi.onClick = [this] { save (".mid", [this] (const File& f) { return proc.writeMidi (f); }); };
        saveWav.onClick = [this] { save (".wav", [this] (const File& f) { return proc.writeWav (f); }); };
        more.setClickingTogglesState (true); more.onClick = [this] { all.setVisible (more.getToggleState()); all.toFront (false); };
        for (auto& [box, id] : std::initializer_list<std::pair<ComboBox*, const char*>> { { &key, "key" }, { &scale, "scale" }, { &start, "start" } })
        { box->addItemList (dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id))->choices, 1); links.add (new AudioProcessorValueTreeState::ComboBoxAttachment (proc.apvts, id, *box)); }
        for (auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> { { "cutoff", "Cutoff" }, { "accents", "Accents" }, { "swing", "Extra swing" }, { "pump", "Pump" }, { "volume", "Volume" } }) addAndMakeVisible (knobs.add (new Knob (proc.apvts, id, name)));
        status.setJustificationType (Justification::centredLeft); setSize (960, 560); refresh(); startTimerHz (30);
    }
    ~Panel() override { setLookAndFeel (nullptr); }
    void paint (Graphics& g) override
    {
        g.fillAll (back); g.setColour (green); g.setFont (FontOptions (22.0f, Font::bold)); g.drawText ("NACHTBASS", 20, 12, 160, 30, Justification::centredLeft);
        g.setColour (dim); g.setFont (FontOptions (14.0f)); g.drawText ("STUDIO   Tech House prototype " JucePlugin_VersionString, 165, 13, 320, 30, Justification::centredLeft);
        g.setFont (FontOptions (12.0f)); g.drawText ("GROOVE", 20, 54, 170, 18, Justification::centredLeft); g.drawText ("SOUND", 20, 262, 170, 18, Justification::centredLeft);
        g.setColour (green); g.fillRect (210, 60, 10, 6); g.setColour (amber); g.fillRect (300, 60, 10, 6); g.setColour (dim); g.drawText ("Foundation", 226, 54, 80, 18, Justification::centredLeft); g.drawText ("Accents", 316, 54, 80, 18, Justification::centredLeft);
    }
    void resized() override
    {
        groove.setBounds (20, 74, 170, 176); sound.setBounds (20, 282, 170, 132); view.setBounds (208, 74, 732, 230); part.setBounds (206, 312, 736, 34);
        generate.setBounds (700, 362, 240, 76); backStep.setBounds (700, 446, 70, 30); seedText.setBounds (772, 446, 50, 30); seed.setBounds (826, 446, 114, 30);
        for (int i = 0; i < knobs.size(); ++i) knobs[i]->setBounds (206 + i * 96, 358, 92, 122);
        auto r = Rectangle<int> (20, 496, 920, 32); const auto next = [&r] (Component& c, int w) { c.setBounds (r.removeFromLeft (w)); r.removeFromLeft (8); };
        next (key, 70); next (scale, 92); next (start, 140); next (preview, 92); next (drag, 110); next (saveMidi, 100); next (saveWav, 100); next (more, 140);
        status.setBounds (20, 530, 920, 24); all.setBounds (20, 74, 920, 414);
    }
private:
    void save (const String& ending, std::function<bool (const File&)> write)
    {
        chooser = std::make_unique<FileChooser> ("Save", File::getSpecialLocation (File::userDesktopDirectory).getChildFile (proc.fileName() + ending), "*" + ending);
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this, write, ending] (const FileChooser& c)
        { const auto f = c.getResult(); if (f == File()) return; note = write (f.withFileExtension (ending)) ? "Saved " + f.getFileName() : "Could not write the file"; noteUntil = Time::getMillisecondCounter() + 4000; });
    }
    void refresh() { if (! seed.hasKeyboardFocus (true)) seed.setText (String (proc.seed()), false); backStep.setEnabled (proc.canStepBack()); }
    void timerCallback() override
    {
        proc.engine.loops.collect(); refresh(); view.repaint();
        const bool on = proc.apvts.getRawParameterValue ("grooves")->load() > 0.5f, midi = proc.apvts.getRawParameterValue ("mode")->load() > 0.5f;
        status.setText (Time::getMillisecondCounter() < noteUntil ? note : midi ? "MIDI mode: your own notes play the foundation sound" : ! on ? "Old project: the phase 0 test pattern plays. Switch Generator on under All parameters" : proc.description(), dontSendNotification);
    }
    Look look; StudioProcessor& proc; GenericAudioProcessorEditor all; PatternView view; DragMidi drag; ChoiceRow groove, sound, part;
    TextButton generate { "GENERATE" }, backStep { "Back" }, saveMidi { "Save MIDI" }, saveWav { "Save WAV" }, preview { "Preview" }, more { "All parameters" };
    TextEditor seed; Label seedText, status; ComboBox key, scale, start; OwnedArray<Knob> knobs; OwnedArray<AudioProcessorValueTreeState::ComboBoxAttachment> links;
    std::unique_ptr<FileChooser> chooser; String note; uint32 noteUntil = 0;
};
} // namespace studio
