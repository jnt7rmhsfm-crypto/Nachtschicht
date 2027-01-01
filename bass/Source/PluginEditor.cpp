#include "PluginEditor.h"

namespace nbui
{
using namespace juce;

LookAndFeel::LookAndFeel()
{
    setColour (Label::textColourId, col::text);
    setColour (ComboBox::backgroundColourId, col::panelHi);
    setColour (ComboBox::outlineColourId, col::line);
    setColour (ComboBox::textColourId, col::text);
    setColour (ComboBox::arrowColourId, col::dim);
    setColour (PopupMenu::backgroundColourId, col::panelHi);
    setColour (PopupMenu::textColourId, col::text);
    setColour (PopupMenu::highlightedBackgroundColourId, col::accent);
    setColour (PopupMenu::highlightedTextColourId, Colours::black);
    setColour (TextButton::buttonColourId, col::panelHi);
    setColour (TextButton::textColourOffId, col::text);
    setColour (TextButton::textColourOnId, Colours::black);
    setColour (TextEditor::backgroundColourId, col::panelHi);
    setColour (TextEditor::textColourId, col::text);
    setColour (TextEditor::outlineColourId, col::line);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool big = s.getProperties()["big"];
    const float t = big ? 5.0f : 2.5f;

    Path track; track.addCentredArc (c.x, c.y, r - t, r - t, 0, a0, a1, true);
    g.setColour (col::line);
    g.strokePath (track, PathStrokeType (t, PathStrokeType::curved, PathStrokeType::rounded));
    Path val; val.addCentredArc (c.x, c.y, r - t, r - t, 0, a0, ang, true);
    g.setColour (big ? col::accent : col::cold.withAlpha (0.85f));
    g.strokePath (val, PathStrokeType (t, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r - t * 2.6f;
    g.setColour (col::panelHi);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    g.setColour (col::line);
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);
    Path p; p.addRoundedRectangle (-1.5f, -kr + 3.0f, 3.0f, kr * 0.5f, 1.5f);
    g.setColour (col::text);
    g.fillPath (p, AffineTransform::rotation (ang).translated (c));
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto base = on ? col::accent : col::panelHi;
    if (over) base = base.brighter (0.12f);
    if (down) base = base.darker (0.2f);
    g.setColour (base);
    g.fillRoundedRectangle (r, 5.0f);
    if (! on) { g.setColour (col::line); g.drawRoundedRectangle (r, 5.0f, 1.0f); }
}

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::panelHi); g.fillRoundedRectangle (r, 5.0f);
    g.setColour (col::line);    g.drawRoundedRectangle (r, 5.0f, 1.0f);
    Path a; const float cx = (float) w - 12.0f, cy = (float) h * 0.5f;
    a.addTriangle (cx - 4, cy - 2, cx + 4, cy - 2, cx, cy + 3);
    g.setColour (col::dim); g.fillPath (a);
}

// -----------------------------------------------------------------------------
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& text, bool isBig) : big (isBig)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 16);
    slider.getProperties().set ("big", isBig);
    auto* param = s.getParameter (id);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.setColour (Slider::textBoxTextColourId, col::dim);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    addAndMakeVisible (slider);
    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (big ? 16.0f : 11.0f, Font::bold));
    label.setColour (Label::textColourId, big ? col::cold : col::text);
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);

    const String unit = param->getLabel();
    const auto range = param->getNormalisableRange();
    const bool isInt = dynamic_cast<AudioParameterInt*> (param) != nullptr;
    slider.textFromValueFunction = [unit, range, isInt] (double v) -> String
    {
        if (isInt) return String ((int) std::round (v));
        if (unit == "Hz") return v >= 1000.0 ? String (v / 1000.0, 1) + " kHz" : String ((int) std::round (v)) + " Hz";
        if (unit == "s")  return v < 1.0 ? String ((int) std::round (v * 1000.0)) + " ms" : String (v, 2) + " s";
        if (unit == "dB") return String (v, 1) + " dB";
        if (unit == "Beat") return String (v, 2) + " Beat";
        if (unit == "st") return (v > 0 ? "+" : "") + String (v, 1) + " st";
        if (unit == "%" || (range.start == 0.0f && range.end == 1.0f)) return String ((int) std::round (v * 100.0)) + " %";
        return String (v, 2);
    };
    slider.valueFromTextFunction = [unit] (const String& t)
    {
        double v = t.retainCharacters ("0123456789.-").getDoubleValue();
        if (t.containsIgnoreCase ("khz")) v *= 1000.0;
        else if (t.containsIgnoreCase ("ms")) v /= 1000.0;
        else if (t.contains ("%") || unit == "%") v /= 100.0;
        return v;
    };
    slider.updateText();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (big ? 22 : 14));
    slider.setBounds (r);
}

Choice::Choice (AudioProcessorValueTreeState& s, const String& id, const String& text)
{
    if (id == "line")
    {
        // bass lines grouped: Tech House, Groovy, Add-ons (headings are not items, so indices still match)
        const auto& lines = nb::bassLines();
        String lastCat;
        for (size_t i = 0; i < lines.size(); ++i)
        {
            if (lastCat != lines[i].category) { lastCat = lines[i].category; box.addSectionHeading (lastCat); }
            box.addItem (lines[i].name, (int) i + 1);
        }
    }
    else
        box.addItemList (s.getParameter (id)->getAllValueStrings(), 1);
    addAndMakeVisible (box);
    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centredLeft);
    label.setFont (FontOptions (11.0f, Font::bold));
    label.setColour (Label::textColourId, col::dim);
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    r.removeFromTop (3);
    box.setBounds (r.removeFromTop (28));
}

// -----------------------------------------------------------------------------
void PatternView::refresh()
{
    const int s = proc.uiStep.load();
    const int l = (int) proc.apvts.getRawParameterValue ("line")->load();
    const int m = (int) proc.apvts.getRawParameterValue ("mode")->load();
    const int st = (int) proc.apvts.getRawParameterValue ("start")->load();
    const bool lg = proc.legacyPatterns.load();
    if (l != line || m != mode || st != start || lg != legacy || (s < 0) != (step < 0))
    { step = s; line = l; mode = m; start = st; legacy = lg; repaint(); }
    else if (s != step)
    {
        if (mode == 1) { step = s; return; }
        repaint (stepArea (step));       // only the old and the new position, not all 8 bars
        step = s;
        repaint (stepArea (step));
    }
}

Rectangle<int> PatternView::stepArea (int s) const
{
    const float sw = ((float) getWidth() - 20.0f) / (float) nb::Pattern::steps;
    int a = s, b = s + 1;
    for (auto& n : proc.currentPattern().notes)
        if (s >= n.step && s < n.step + n.length) { a = jmin (a, n.step); b = jmax (b, n.step + n.length); }
    return Rectangle<float> (10.0f + (float) a * sw, 0.0f, (float) (b - a) * sw, (float) getHeight()).getSmallestIntegerContainer().expanded (2, 0);
}

void PatternView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panel);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);

    if (mode == 1)
    {
        g.setColour (col::dim);
        g.setFont (FontOptions (14.0f));
        g.drawFittedText (String::fromUTF8 ("MIDI spielen: Nachtbass spielt genau deine Noten aus dem Piano Roll.\n"
                                            "Überlappende Noten gleiten (Glide). Der Pattern-Generator ist aus."),
                          getLocalBounds().reduced (16), Justification::centred, 3);
        return;
    }

    auto area = r.reduced (10.0f, 10.0f);
    const auto& pat = proc.currentPattern();
    const float sw = area.getWidth() / (float) nb::Pattern::steps;
    const auto clip = g.getClipBounds().toFloat();
    // bars and beats
    for (int i = 0; i <= nb::Pattern::steps; i += 4)
    {
        const float gx = area.getX() + (float) i * sw;
        if (gx < clip.getX() - 2.0f || gx > clip.getRight() + 2.0f) continue;
        g.setColour (i % 16 == 0 ? col::line.brighter (0.3f) : col::line.withAlpha (0.5f));
        g.drawVerticalLine ((int) (area.getX() + i * sw), area.getY(), area.getBottom());
    }
    // the turnaround (bars 7-8) gets a slightly lighter background
    g.setColour (col::accent.withAlpha (0.05f));
    g.fillRect (area.withTrimmedLeft (96 * sw));

    int lo = 99, hi = -99;
    for (auto& n : pat.notes) { lo = jmin (lo, n.semi); hi = jmax (hi, n.semi); }
    const float range = (float) jmax (6, hi - lo + 2);
    for (auto& n : pat.notes)
    {
        const float y = area.getBottom() - (float) (n.semi - lo + 1) / range * area.getHeight();
        auto nr = Rectangle<float> (area.getX() + n.step * sw + 0.5f, y - 3.0f, jmax (2.0f, n.length * sw - 1.0f), 6.0f);
        if (! nr.intersects (clip)) continue;
        const bool playing = step >= n.step && step < n.step + n.length;
        g.setColour ((playing ? col::cold : col::accent).withAlpha (0.45f + 0.55f * n.velocity));
        g.fillRoundedRectangle (nr, 2.0f);
    }
    if (step >= 0)
    {
        g.setColour (col::cold.withAlpha (0.35f));
        g.fillRect (area.getX() + step * sw, area.getY(), sw, area.getHeight());
    }
    else if (start == 0)
    {
        g.setColour (col::dim);
        g.setFont (FontOptions (12.0f));
        g.drawText (String::fromUTF8 ("Lege eine lange Note ins Piano Roll (A = Tonart). Kanal muten = still."),
                    area.removeFromBottom (16.0f), Justification::centredRight);
    }
}

// -----------------------------------------------------------------------------
DragTile::DragTile (String t, String s, std::function<File()> m) : title (std::move (t)), sub (std::move (s)), make (std::move (m))
{
    setMouseCursor (MouseCursor::DraggingHandCursor);
}

void DragTile::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (isMouseOver() || dragging ? col::panelHi.brighter (0.15f) : col::panelHi);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (dragging ? col::accent : col::line);
    g.drawRoundedRectangle (r, 6.0f, 1.2f);
    g.setColour (col::cold);
    g.setFont (FontOptions (15.0f, Font::bold));
    g.drawText (title, r.withTrimmedBottom (r.getHeight() * 0.45f).withTrimmedLeft (14), Justification::bottomLeft);
    g.setColour (col::dim);
    g.setFont (FontOptions (11.0f));
    g.drawText (sub, r.withTrimmedTop (r.getHeight() * 0.55f).withTrimmedLeft (14), Justification::topLeft);
}

void DragTile::mouseDrag (const MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6) return;
    dragging = true;
    repaint();
    auto f = make();
    if (f.existsAsFile())
        DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [this] { dragging = false; repaint(); });
    else
        dragging = false;
}
} // namespace nbui

// =============================================================================
using namespace juce;
using namespace nbui;

NachtbassEditor::NachtbassEditor (NachtbassProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      line (p.apvts, "line", "BASSLINIE"), key (p.apvts, "key", "TONART"), model (p.apvts, "model", "CHARAKTER"),
      patternView (p),
      kSub (p.apvts, "sub", "SUB", true), kBiss (p.apvts, "biss", "BISS", true), kCutoff (p.apvts, "cutoff", "CUTOFF", true),
      kDrive (p.apvts, "drive", "DRIVE", true), kPump (p.apvts, "pump", "PUMP", true),
      midiTile ("MIDI ziehen", "8 Takte in den Piano Roll", [&p] { return p.exportMidi(); }),
      wavTile ("WAV ziehen", "8 Takte als Audio in die Playlist", [&p] { return p.renderWav(); })
{
    setLookAndFeel (&lnf);
    setOpaque (true);

    const auto& ps = nb::presets();
    String lastCat;
    for (size_t i = 0; i < ps.size(); ++i)
    {
        if (lastCat != ps[i].category) { lastCat = ps[i].category; presetBox.addSectionHeading (lastCat); }
        presetBox.addItem (ps[i].name, (int) i + 1);
    }
    presetBox.setSelectedId (p.presetIndex.load() + 1, dontSendNotification);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.loadPreset (presetBox.getSelectedId() - 1); };
    prevPreset.onClick = [this] { const int n = (int) nb::presets().size(); proc.loadPreset ((jmax (0, proc.presetIndex.load()) + n - 1) % n); };
    nextPreset.onClick = [this] { proc.loadPreset ((proc.presetIndex.load() + 1) % (int) nb::presets().size()); };
    prevLine.onClick = [this] { proc.stepLine (-1); };
    nextLine.onClick = [this] { proc.stepLine (1); };

    auto setMode = [this] (int m)
    {
        if (auto* par = proc.apvts.getParameter ("mode"))
        { par->beginChangeGesture(); par->setValueNotifyingHost (par->convertTo0to1 ((float) m)); par->endChangeGesture(); }
    };
    modePattern.onClick = [setMode] { setMode (0); };
    modeMidi.onClick = [setMode] { setMode (1); };
    play.onClick = [this] { proc.preview = ! proc.preview.load(); };
    expert.onClick = [this] { proc.expertView = ! proc.expertView; showPage(); };

    for (auto* c : std::initializer_list<Component*> { &presetBox, &prevPreset, &nextPreset, &modePattern, &modeMidi, &play, &expert,
                                                        &prevLine, &nextLine, &line, &key, &model, &patternView,
                                                        &kSub, &kBiss, &kCutoff, &kDrive, &kPump, &midiTile, &wavTile, &hint, &newPatterns })
        addAndMakeVisible (c);

    hint.setFont (FontOptions (11.0f));
    hint.setColour (Label::textColourId, col::dim);
    hint.setJustificationType (Justification::centredRight);
    hint.setText (String::fromUTF8 ("Cutoff ist frei für deine Automation: Presets fassen ihn nie an."), dontSendNotification);

    newPatterns.onClick = [this] { proc.useNewPatterns(); };

    // expert page: every other parameter
    auto& s = p.apvts;
    const std::pair<const char*, String> knobs[] {
        { "reso", "Resonanz" }, { "fBase", "Filter Basis" }, { "fEnv", String::fromUTF8 ("Filter Hüllk.") },
        { "fDecay", "Filter Decay" }, { "velFilter", "Vel > Filter" }, { "keyTrack", "Keytrack" },
        { "aDecay", "Amp Decay" }, { "aSustain", "Amp Sustain" }, { "aRelease", "Amp Release" },
        { "glide", "Glide" }, { "wave", "Saw > Square" }, { "detune", "Detune" },
        { "punch", "Punch" }, { "drift", "Analog Drift" }, { "subWarm", String::fromUTF8 ("Sub Wärme") },
        { "pumpLen", String::fromUTF8 ("Pump Länge") }, { "swing", "Swing" }, { "volume", "Volume" },
        { "octave", "Oktave MIDI" }, { "farbe", "Farbe" }, { "pitchEnv", "Pitch Env" }, { "pitchDecay", "Pitch Decay" },
        { "chorus", "Chorus" }, { "dreck", "Dreck" }, { "bissHp", "Biss Low Cut" },
    };
    for (auto& k : knobs) expertItems.push_back (std::make_unique<Knob> (s, k.first, k.second));
    expertItems.push_back (std::make_unique<Choice> (s, "filterType", "FILTER TYP"));
    expertItems.push_back (std::make_unique<Choice> (s, "catchOct", "BISS OKTAVE"));
    expertItems.push_back (std::make_unique<Choice> (s, "subOct", "SUB OKTAVE"));
    expertItems.push_back (std::make_unique<Choice> (s, "start", "START (PATTERN)"));
    for (auto& c : expertItems) addChildComponent (*c);

    setSize (780, 520);
    showPage();
    timerCallback();
    startTimerHz (24);
}

NachtbassEditor::~NachtbassEditor() { setLookAndFeel (nullptr); }

void NachtbassEditor::showPage()
{
    const bool ex = proc.expertView;
    for (auto& c : expertItems) c->setVisible (ex);
    for (auto* c : std::initializer_list<Component*> { &patternView, &kSub, &kBiss, &kCutoff, &kDrive, &kPump }) c->setVisible (! ex);
    expert.setToggleState (ex, dontSendNotification);
    resized();
}

void NachtbassEditor::paint (Graphics& g)
{
    g.fillAll (col::bg);
    auto top = getLocalBounds().removeFromTop (60).reduced (20, 0);
    g.setColour (col::cold);
    g.setFont (FontOptions (24.0f, Font::bold));
    g.drawText ("NACHTBASS", top, Justification::centredLeft);
    g.setColour (col::accent);
    g.fillRect (20, 46, 40, 3);
}

void NachtbassEditor::resized()
{
    auto r = getLocalBounds().reduced (20, 0);
    auto top = r.removeFromTop (60);
    top.removeFromLeft (200);
    auto pr = top.withSizeKeepingCentre (top.getWidth(), 32);
    nextPreset.setBounds (pr.removeFromRight (32));
    pr.removeFromRight (4);
    prevPreset.setBounds (pr.removeFromRight (32));
    pr.removeFromRight (6);
    presetBox.setBounds (pr);

    r.removeFromTop (6);
    auto row = r.removeFromTop (46);
    modePattern.setBounds (row.removeFromLeft (100).withTrimmedTop (17));
    row.removeFromLeft (4);
    modeMidi.setBounds (row.removeFromLeft (120).withTrimmedTop (17));
    row.removeFromLeft (16);
    auto lr = row.removeFromLeft (215);
    nextLine.setBounds (lr.removeFromRight (28).withTrimmedTop (17));
    lr.removeFromRight (4);
    prevLine.setBounds (lr.removeFromRight (28).withTrimmedTop (17));
    lr.removeFromRight (4);
    line.setBounds (lr);
    row.removeFromLeft (12);
    key.setBounds (row.removeFromLeft (64));
    play.setBounds (row.removeFromRight (70).withTrimmedTop (17));
    row.removeFromLeft (10);
    row.removeFromRight (10);
    model.setBounds (row);

    auto bottom = r.removeFromBottom (86);
    bottom.removeFromBottom (14);
    auto hb = bottom.removeFromBottom (18);
    hint.setBounds (hb);
    newPatterns.setBounds (hb.removeFromRight (420));
    expert.setBounds (bottom.removeFromRight (120).withSizeKeepingCentre (120, 36));
    bottom.removeFromRight (16);
    const int tw = (bottom.getWidth() - 12) / 2;
    midiTile.setBounds (bottom.removeFromLeft (tw));
    bottom.removeFromLeft (12);
    wavTile.setBounds (bottom.removeFromLeft (tw));

    r.removeFromTop (12);
    r.removeFromBottom (8);
    if (! proc.expertView)
    {
        patternView.setBounds (r.removeFromTop (110));
        r.removeFromTop (14);
        const int kw = r.getWidth() / 5;
        for (auto* k : { &kSub, &kBiss, &kCutoff, &kDrive, &kPump })
            k->setBounds (r.removeFromLeft (kw).reduced (8, 0));
    }
    else
    {
        const int cols = 8, rows = 4;
        const int cw = r.getWidth() / cols, rh = r.getHeight() / rows;
        for (size_t i = 0; i < expertItems.size(); ++i)
        {
            const int c = (int) i % cols, rr = (int) i / cols;
            auto cell = Rectangle<int> (r.getX() + c * cw, r.getY() + rr * rh, cw, rh).reduced (5, 4);
            if (dynamic_cast<Choice*> (expertItems[i].get()) != nullptr) cell = cell.withSizeKeepingCentre (cell.getWidth(), 48);
            expertItems[i]->setBounds (cell);
        }
    }
}

void NachtbassEditor::timerCallback()
{
    const int m = (int) proc.apvts.getRawParameterValue ("mode")->load();
    modePattern.setToggleState (m == 0, dontSendNotification);
    modeMidi.setToggleState (m == 1, dontSendNotification);
    play.setToggleState (proc.preview.load(), dontSendNotification);
    line.setEnabled (m == 0); prevLine.setEnabled (m == 0); nextLine.setEnabled (m == 0);
    const bool old = proc.legacyPatterns.load();
    newPatterns.setVisible (old); hint.setVisible (! old);
    presetBox.setTextWhenNothingSelected (proc.presetName);      // a sound from an older version: name it, even if it left the list
    if (presetBox.getSelectedId() != proc.presetIndex.load() + 1) presetBox.setSelectedId (proc.presetIndex.load() + 1, dontSendNotification);
    patternView.refresh();
}
