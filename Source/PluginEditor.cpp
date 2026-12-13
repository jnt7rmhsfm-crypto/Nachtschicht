#include "PluginEditor.h"

namespace ui
{
using namespace juce;

// =============================================================================
LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId, col::dim);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Label::textColourId, col::text);
    setColour (ComboBox::backgroundColourId, col::panelHi);
    setColour (ComboBox::outlineColourId, col::line);
    setColour (ComboBox::textColourId, col::text);
    setColour (ComboBox::arrowColourId, col::dim);
    setColour (PopupMenu::backgroundColourId, col::panelHi);
    setColour (PopupMenu::textColourId, col::text);
    setColour (PopupMenu::highlightedBackgroundColourId, col::accent);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::buttonColourId, col::panelHi);
    setColour (TextButton::textColourOffId, col::text);
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (TextEditor::backgroundColourId, col::panelHi);
    setColour (TextEditor::textColourId, col::text);
    setColour (TextEditor::outlineColourId, col::line);
    setColour (TextEditor::focusedOutlineColourId, col::dim);
    setColour (CaretComponent::caretColourId, col::cold);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool big = s.getProperties()["big"];
    const float t = big ? 3.5f : 2.5f;

    Path track; track.addCentredArc (c.x, c.y, r - t, r - t, 0, a0, a1, true);
    g.setColour (col::line);
    g.strokePath (track, PathStrokeType (t, PathStrokeType::curved, PathStrokeType::rounded));

    Path val; val.addCentredArc (c.x, c.y, r - t, r - t, 0, a0, ang, true);
    g.setColour (big ? col::accent : col::cold.withAlpha (s.isEnabled() ? 0.9f : 0.3f));
    g.strokePath (val, PathStrokeType (t, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r - t * 3.0f;
    g.setColour (col::panelHi);
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
    Path p; p.addRoundedRectangle (-1.2f, -kr + 2.0f, 2.4f, kr * 0.55f, 1.2f);
    g.setColour (col::text);
    g.fillPath (p, AffineTransform::rotation (ang).translated (c));
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto base = on ? col::accent : col::panelHi;
    if (b.getProperties()["hero"]) base = col::accent;
    if (over) base = base.brighter (0.12f);
    if (down) base = base.darker (0.2f);
    g.setColour (base);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (col::line);
    if (! on && ! (bool) b.getProperties()["hero"]) g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    g.setColour (on ? col::accent.withAlpha (0.9f) : (over ? col::panelHi.brighter (0.1f) : col::panelHi));
    g.fillRoundedRectangle (r, 4.0f);
    if (! on) { g.setColour (col::line); g.drawRoundedRectangle (r, 4.0f, 1.0f); }
    g.setColour (on ? Colours::white : col::dim);
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText (b.getButtonText(), r, Justification::centred);
}

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (col::panelHi); g.fillRoundedRectangle (r, 4.0f);
    g.setColour (col::line);    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    Path a; const float cx = (float) w - 12.0f, cy = (float) h * 0.5f;
    a.addTriangle (cx - 4, cy - 2, cx + 4, cy - 2, cx, cy + 3);
    g.setColour (col::dim); g.fillPath (a);
}

// =============================================================================
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& text, bool isBig) : big (isBig)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 70, 14);
    slider.getProperties().set ("big", isBig);
    auto* param = s.getParameter (id);
    slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    slider.setColour (Slider::textBoxTextColourId, col::dim);
    slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    slider.setColour (Slider::textBoxHighlightColourId, col::accent.withAlpha (0.4f));
    addAndMakeVisible (slider);
    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (big ? 14.0f : 11.0f, Font::bold));
    label.setColour (Label::textColourId, big ? col::cold : col::text);
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);

    // readable values: %, Hz/kHz, ms/s, dB, semitones
    const String unit = param->getLabel();
    const auto range = param->getNormalisableRange();
    const bool isInt = dynamic_cast<AudioParameterInt*> (param) != nullptr;
    slider.textFromValueFunction = [unit, range, isInt] (double v) -> String
    {
        if (isInt) return String ((int) std::round (v));
        if (unit == "Hz") return v >= 1000.0 ? String (v / 1000.0, 1) + " kHz" : String ((int) std::round (v)) + " Hz";
        if (unit == "s")  return v < 1.0 ? String ((int) std::round (v * 1000.0)) + " ms" : String (v, 2) + " s";
        if (unit == "dB") return String (v, 1) + " dB";
        if (unit == "ct") return String (v, 1) + " ct";
        if (unit == "st") return (v > 0 ? "+" : "") + String (v, 1) + " st";
        if (unit == "%")  return String ((int) std::round (v * 100.0)) + " %";
        if (range.start == 0.0f && range.end == 1.0f) return String ((int) std::round (v * 100.0)) + " %";
        return String (v, 2);
    };
    slider.valueFromTextFunction = [unit] (const String& t)
    {
        double v = t.retainCharacters ("0123456789.-").getDoubleValue();
        if (t.containsIgnoreCase ("khz")) v *= 1000.0;
        else if (t.containsIgnoreCase ("ms")) v /= 1000.0;
        else if (t.contains ("%")) v /= 100.0;
        return v;
    };
    slider.updateText();
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (big ? 18 : 14));
    slider.setBounds (r);
}

Choice::Choice (AudioProcessorValueTreeState& s, const String& id, const String& text)
{
    box.addItemList (s.getParameter (id)->getAllValueStrings(), 1);
    addAndMakeVisible (box);
    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (FontOptions (11.0f, Font::bold));
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
}

void Choice::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (14));
    r.removeFromTop (4);
    box.setBounds (r.removeFromTop (24).reduced (2, 0));
}

Toggle::Toggle (AudioProcessorValueTreeState& s, const String& id, const String& text)
{
    button.setButtonText (text);
    addAndMakeVisible (button);
    att = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (s, id, button);
}

// =============================================================================
void PatternView::refresh()
{
    auto p = proc.getPattern();
    const int s = proc.uiStep.load();
    const bool w = proc.waitingForNote.load();
    if (p != pattern || s != step || w != waiting) { pattern = p; step = s; waiting = w; repaint(); }
}

void PatternView::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::bg);
    g.fillRoundedRectangle (r, 6.0f);

    const float w = r.getWidth() / (float) ns::patternSteps;
    for (int i = 0; i <= ns::patternSteps; i += 4)
    {
        g.setColour (i % 16 == 0 ? col::line.brighter (0.3f) : col::line.withAlpha (0.5f));
        g.drawVerticalLine ((int) (r.getX() + i * w), r.getY() + 4, r.getBottom() - 4);
    }
    g.setColour (col::dim);
    g.setFont (FontOptions (10.0f));
    for (int b = 0; b < 8; ++b)
        g.drawText (String (b + 1), (int) (r.getX() + b * 16 * w + 4), (int) r.getY() + 2, 20, 12, Justification::left);

    if (step >= 0)
    {
        g.setColour (col::accent.withAlpha (0.18f));
        g.fillRect (r.getX() + step * w, r.getY(), w, r.getHeight());
    }

    if (waiting)
    {
        g.setColour (col::cold);
        g.setFont (FontOptions (13.0f, Font::bold));
        g.drawText (String::fromUTF8 ("Modus \"Note (Mute)\": Lege eine lange Note in den Piano Roll, dann spielt die Melodie"),
                    r.withTrimmedBottom (r.getHeight() * 0.5f), Justification::centredBottom);
    }

    if (pattern == nullptr || pattern->notes.empty())
    {
        g.setColour (col::dim);
        g.drawText (String::fromUTF8 ("Würfeln für eine neue Melodie"), r, Justification::centred);
        return;
    }

    const auto gp = ns::readGen (proc.apvts);
    const auto role = proc.effectiveRole();
    int lo = 127, hi = 0;
    for (auto& n : pattern->notes)
    {
        const int pch = ns::notePitch (n, role, gp.key, gp.scale, gp.octave, 0);
        lo = jmin (lo, pch); hi = jmax (hi, pch);
    }
    lo -= 2; hi += 2;
    const float rowH = (r.getHeight() - 20.0f) / (float) jmax (1, hi - lo);

    for (auto& n : pattern->notes)
    {
        const int pch = ns::notePitch (n, role, gp.key, gp.scale, gp.octave, 0);
        const float y = r.getBottom() - 6.0f - (float) (pch - lo) * rowH;
        Rectangle<float> nr (r.getX() + n.step * w + 0.5f, y - jmax (3.0f, rowH) * 0.5f, jmax (2.0f, n.length * w - 1.0f), jmax (3.0f, rowH * 0.9f));
        const bool playing = step >= n.step && step < n.step + n.length;
        g.setColour (playing ? Colours::white : (n.accent ? col::accent : col::cold.withAlpha (0.8f * n.velocity + 0.2f)));
        g.fillRoundedRectangle (nr, 1.5f);
    }
}

// =============================================================================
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

// =============================================================================
MainView::MainView (NachtschichtProcessor& p)
    : proc (p),
      genOn (p.apvts, "genOn", "AUTO"), lockSound (p.apvts, "lockSound", "Sound"), lockKey (p.apvts, "lockKey", "Tonart"),
      lockRhythm (p.apvts, "lockRhythm", "Rhythmus"), lockNotes (p.apvts, "lockNotes", String::fromUTF8 ("Töne")),
      key (p.apvts, "key", "TONART"), scale (p.apvts, "scale", "SKALA"), groove (p.apvts, "groove", "GROOVE"), role (p.apvts, "role", "ROLLE"),
      form (p.apvts, "chords", "AKKORDE"), harmony (p.apvts, "harmony", "ZWEITE STIMME"), trigger (p.apvts, "trigger", "START"),
      density (p.apvts, "density", "Dichte"), swing (p.apvts, "swing", "Swing"), octave (p.apvts, "octave", "Oktave"),
      arc (p.apvts, "arc", "Spannung"), candy (p.apvts, "candy", "Ear Candy"),
      patternView (p),
      midiTile ("MIDI ziehen", "8 Takte in den Piano Roll", [&p] { return p.exportMidi(); }),
      wavTile ("WAV ziehen", "8 Takte als Audio in die Playlist", [&p] { return p.renderWav(); }),
      sFilter (p.apvts, "cutoff", "FILTER", true), sDensity (p.apvts, "density", "DICHTE", true), sDrive (p.apvts, "mGrit", "DRUCK", true),
      sSpace (p.apvts, "mSpace", "RAUM", true), sVolume (p.apvts, "volume", String::fromUTF8 ("LAUTSTÄRKE"), true),
      sKey (p.apvts, "key", "TONART"), sChords (p.apvts, "chords", "AKKORDE")
{
    setLookAndFeel (&lnf);

    // --- browser
    for (auto* c : { &category, &presetBox }) addAndMakeVisible (c);
    category.addItem ("Alle Sounds", 1);
    category.addItem ("Favoriten", 2);
    category.addItem ("Tech House (alle)", 3);
    int id = 4;
    for (auto& c : ns::presetCategories()) category.addItem (c, id++);
    category.setSelectedId (3, dontSendNotification);
    category.onChange = [this] { rebuildPresetList(); };
    presetBox.onChange = [this]
    {
        const int i = presetBox.getSelectedItemIndex();
        if (i >= 0 && i < listed.size() && listed[i] != proc.getPresetIndex()) { proc.loadPreset (listed[i]); shownPreset = -1; }
    };
    search.setTextToShowWhenEmpty ("Suche ...", col::dim);
    search.onTextChange = [this] { rebuildPresetList(); };
    addAndMakeVisible (search);

    for (auto* b : { &prevBtn, &nextBtn, &favBtn, &randBtn, &previewBtn }) addAndMakeVisible (b);
    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (1); };
    favBtn.onClick  = [this] { proc.toggleFavourite (proc.getPresetIndex()); shownPreset = -1; if (category.getSelectedId() == 2) rebuildPresetList(); };
    randBtn.onClick = [this]
    {
        const int cid = category.getSelectedId();
        proc.randomPreset (cid >= 4 ? category.getText() : (cid == 3 ? String ("Tech House") : String()));
    };
    previewBtn.setButtonText (String::fromUTF8 ("\u25B6  PLAY"));
    previewBtn.setClickingTogglesState (true);
    previewBtn.onClick = [this] { proc.preview = previewBtn.getToggleState(); };
    diceBtn.setButtonText (String::fromUTF8 ("WÜRFELN"));

    // --- generator
    diceBtn.getProperties().set ("hero", true);
    diceBtn.onClick = [this] { proc.dice(); };
    mutateBtn.onClick = [this] { proc.mutate(); };
    undoBtn.onClick = [this] { proc.undo(); };
    for (Component* c : std::initializer_list<Component*> { &diceBtn, &mutateBtn, &undoBtn, &genOn, &lockSound, &lockKey, &lockRhythm, &lockNotes,
                                                             &key, &scale, &groove, &role, &form, &harmony, &trigger,
                                                             &density, &swing, &octave, &arc, &candy, &patternView, &midiTile, &wavTile })
        addAndMakeVisible (c);

    // --- sound sections, two pages: { title, { param ids } }
    struct Def { const char* title; std::vector<std::pair<const char*, const char*>> items; };
    using Rows = std::vector<std::vector<Def>>;
    const Rows klang {
        { { "OSZILLATOREN", { { "osc1Wave", "Osc 1" }, { "osc2Wave", "Osc 2" }, { "osc2Semi", "Halbton" }, { "osc2Detune", "Detune" }, { "oscMix", "Mix" }, { "pulseWidth", "Puls" },
                              { "shape", "Shape" }, { "fmRatio", "FM Ratio" }, { "subLevel", "Sub" }, { "noiseLevel", "Noise" } } },
          { "UNISON & ANALOG", { { "unison", "Stimmen" }, { "uniDetune", "Detune" }, { "uniWidth", "Breite" }, { "drift", "Drift" } } } },
        { { "FILTER", { { "filterType", "Typ" }, { "cutoff", "CUTOFF" }, { "reso", "Resonanz" }, { "envAmt", "Env" }, { "drive", "Drive" }, { "keyTrack", "Key" } } },
          { "FILTER-HÜLLKURVE", { { "fA", "A" }, { "fD", "D" }, { "fS", "S" }, { "fR", "R" } } },
          { "LAUTSTÄRKE-HÜLLKURVE", { { "aA", "A" }, { "aD", "D" }, { "aS", "S" }, { "aR", "R" } } } },
        { { "SPIEL", { { "polyMode", "Modus" }, { "glide", "Glide" }, { "accent", "Akzent" }, { "velSens", "Velocity" } } },
          { "PITCH-HÜLLKURVE", { { "pEnvAmt", "Menge" }, { "pEnvDecay", "Decay" } } },
          { "VOKAL", { { "vowel", "Vokal" }, { "formant", "Formant" } } },
          { "MAKROS", { { "mDark", "DARK" }, { "mGrit", "GRIT" }, { "mSpace", "SPACE" }, { "mMove", "MOVEMENT" } } } },
        { { "EFFEKTE", { { "sat", "Sättigung" }, { "crush", "Crush" }, { "chorus", "Chorus" }, { "delayMix", "Delay" }, { "delayTime", "Zeit" }, { "delayFb", "Feedback" },
                         { "reverbMix", "Hall" }, { "reverbSize", "Grösse" }, { "pump", "Sidechain" }, { "width", "Breite" }, { "volume", "Volume" } } } } };
    const Rows modFx {
        { { "LFO 1", { { "lfoRate", "Rate" }, { "lfoShape", "Form" }, { "lfoTarget", "Ziel" }, { "lfoDepth", "Tiefe" } } },
          { "LFO 2", { { "lfo2Rate", "Rate" }, { "lfo2Shape", "Form" }, { "lfo2Target", "Ziel" }, { "lfo2Depth", "Tiefe" } } },
          { "MOD 1", { { "m1Src", "Quelle" }, { "m1Dst", "Ziel" }, { "m1Amt", "Menge" } } } },
        { { "MOD 2", { { "m2Src", "Quelle" }, { "m2Dst", "Ziel" }, { "m2Amt", "Menge" } } },
          { "GATE", { { "gate", "Gate" }, { "gatePattern", "Muster" } } },
          { "CHORUS", { { "chorusMode", "Typ" }, { "chorus", "Menge" } } },
          { "DELAY", { { "delayMode", "Typ" }, { "delayMix", "Mix" }, { "delayTime", "Zeit" }, { "delayFb", "Feedback" } } },
          { "AUTO-FX", { { "autoFx", "Folgt Rhythmus" } } } },
        { { "RAUM & DRUCK", { { "reverbMix", "Hall" }, { "reverbSize", "Grösse" }, { "width", "Breite" }, { "pump", "Sidechain" }, { "sat", "Sättigung" }, { "crush", "Crush" }, { "volume", "Volume" } } },
          { "MAKROS", { { "mDark", "DARK" }, { "mGrit", "GRIT" }, { "mSpace", "SPACE" }, { "mMove", "MOVEMENT" } } } } };

    const int top = 366, rowH = 88, cellW = 76, gap = 18;
    auto place = [&] (const Rows& rows, int pg)
    {
        for (size_t ri = 0; ri < rows.size(); ++ri)
        {
            int x = 12;
            const int y = top + (int) ri * rowH;
            for (auto& sec : rows[ri])
            {
                const int startX = x;
                for (auto& [pid, text] : sec.items)
                {
                    Component* c = nullptr;
                    const bool isChoice = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (pid)) != nullptr;
                    const bool big = String (pid) == "cutoff";
                    if (isChoice) c = soundControls.add (new Choice (proc.apvts, pid, String::fromUTF8 (text)));
                    else          c = soundControls.add (new Knob (proc.apvts, pid, String::fromUTF8 (text), big));
                    addChildComponent (c);
                    const int w = isChoice ? cellW + 14 : (big ? cellW + 20 : cellW);
                    layout.push_back ({ c, isChoice ? Rectangle<int> (x, y + 20, w, 44) : Rectangle<int> (x, y + 13, w, rowH - 15), pg });
                    x += w;
                }
                sections[pg].push_back ({ String::fromUTF8 (sec.title), Rectangle<int> (startX - 6, y, x - startX + 12, rowH - 4) });
                x += gap;
            }
        }
    };
    place (klang, 0);
    place (modFx, 1);

    const char* pageNames[] { "KLANG", "MODULATION & FX" };
    for (int i = 0; i < 2; ++i)
    {
        pageBtn[i].setButtonText (pageNames[i]);
        pageBtn[i].setClickingTogglesState (false);
        pageBtn[i].onClick = [this, i] { showPage (i); };
        addAndMakeVisible (pageBtn[i]);
    }
    showPage (0);

    // --- simple page vs. expert page
    for (Component* c : std::initializer_list<Component*> { &sFilter, &sDensity, &sDrive, &sSpace, &sVolume, &sKey, &sChords })
    {
        addChildComponent (c);
        simpleOnly.push_back (c);
    }
    for (Component* c : std::initializer_list<Component*> { &mutateBtn, &genOn, &lockSound, &lockKey, &lockRhythm, &lockNotes, &key, &scale, &groove, &role,
                                                             &form, &harmony, &trigger, &density, &swing, &octave, &arc, &candy, &pageBtn[0], &pageBtn[1] })
        expertOnly.push_back (c);
    expertBtn.setClickingTogglesState (false);
    expertBtn.onClick = [this] { proc.expertView = ! proc.expertView; applyMode(); };
    addAndMakeVisible (expertBtn);
    applyMode();

    rebuildPresetList();
    startTimerHz (30);
}

MainView::~MainView() { setLookAndFeel (nullptr); }

void MainView::applyMode()
{
    const bool ex = proc.expertView;
    for (auto* c : expertOnly) c->setVisible (ex);
    for (auto* c : simpleOnly) c->setVisible (! ex);
    expertBtn.setButtonText (ex ? String::fromUTF8 ("EINFACH") : String::fromUTF8 ("EXPERTE"));
    expertBtn.setToggleState (ex, dontSendNotification);
    showPage (page);
    resized();
    repaint();
}

void MainView::showPage (int p)
{
    page = p;
    for (auto& l : layout) l.comp->setVisible (proc.expertView && l.page == page);
    for (int i = 0; i < 2; ++i) pageBtn[i].setToggleState (i == page, dontSendNotification);
    repaint();
}

void MainView::rebuildPresetList()
{
    const auto& lib = ns::presetLibrary();
    const int cid = category.getSelectedId();
    const auto cat = category.getText();
    const auto q = search.getText().trim();
    listed.clear();
    presetBox.clear (dontSendNotification);
    for (size_t i = 0; i < lib.size(); ++i)
    {
        const auto& p = lib[i];
        if (cid == 2 && ! proc.isFavourite ((int) i)) continue;
        if (cid == 3 && ! p.curated) continue;
        if (cid >= 4 && p.category != cat) continue;
        if (q.isNotEmpty() && ! p.name.containsIgnoreCase (q) && ! p.category.containsIgnoreCase (q)) continue;
        listed.add ((int) i);
        presetBox.addItem ((proc.isFavourite ((int) i) ? "* " : "") + p.name, listed.size());
    }
    shownPreset = -1;
    selectPresetInList();
}

void MainView::selectPresetInList()
{
    const int cur = proc.getPresetIndex();
    if (cur == shownPreset) return;
    shownPreset = cur;
    const int idx = listed.indexOf (cur);
    if (idx >= 0) presetBox.setSelectedItemIndex (idx, dontSendNotification);
    else presetBox.setText (ns::presetLibrary()[(size_t) cur].name, dontSendNotification);
    favBtn.setToggleState (proc.isFavourite (cur), dontSendNotification);
    repaint();
}

void MainView::stepPreset (int delta)
{
    if (listed.isEmpty()) return;
    int idx = listed.indexOf (proc.getPresetIndex());
    idx = idx < 0 ? 0 : (idx + delta + listed.size()) % listed.size();
    proc.loadPreset (listed[idx]);
}

void MainView::timerCallback()
{
    patternView.refresh();
    selectPresetInList();
    const bool hostRun = proc.hostIsPlaying.load();
    const bool on = hostRun || proc.preview.load();
    if (previewBtn.getToggleState() != on || previewBtn.isEnabled() == hostRun)
    {
        previewBtn.setToggleState (on, dontSendNotification);
        previewBtn.setButtonText (String::fromUTF8 (on ? "\u25A0  STOP" : "\u25B6  PLAY"));
        previewBtn.setEnabled (! hostRun);
    }
}

void MainView::paint (Graphics& g)
{
    g.fillAll (col::bg);

    // header
    g.setColour (col::panel);
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (col::cold);
    g.setFont (FontOptions (26.0f, Font::bold));
    g.drawText ("NACHTSCHICHT", 16, 10, 260, 36, Justification::centredLeft);
    g.setColour (col::accent);
    g.fillRect (16, 44, 36, 2);

    const auto& pr = ns::presetLibrary()[(size_t) proc.getPresetIndex()];
    if (! proc.expertView)
    {
        // simple page: what the sound is, the melody, five knobs
        g.setColour (col::cold);
        g.setFont (FontOptions (15.0f, Font::bold));
        g.drawText (pr.name, 20, 64, 400, 22, Justification::centredLeft);
        g.setColour (col::dim);
        g.setFont (FontOptions (13.0f));
        g.drawText (pr.category + (pr.info.isNotEmpty() ? "   |   " + pr.info : String()), 20, 64, 1148, 22, Justification::centredRight);
        g.setColour (col::panel);
        g.fillRoundedRectangle (8.0f, 488.0f, (float) getWidth() - 16.0f, 224.0f, 8.0f);
        g.setColour (col::dim);
        g.setFont (FontOptions (11.0f, Font::bold));
        g.drawText (String::fromUTF8 ("Der Sound ist fertig. Diese Regler sind nur zum Feinschliff, Doppelklick setzt zurück."), 20, 494, 1140, 16, Justification::centred);
        return;
    }

    // generator panel
    g.setColour (col::panel);
    g.fillRoundedRectangle (8.0f, 64.0f, (float) getWidth() - 16.0f, 268.0f, 8.0f);
    g.setColour (col::dim);
    g.setFont (FontOptions (11.0f, Font::bold));
    g.drawText ("MELODIE-GENERATOR", 20, 70, 200, 14, Justification::left);
    g.drawText ("SPERREN", 20, 146, 200, 14, Justification::left);
    g.drawText ("8 TAKTE", 440, 70, 200, 14, Justification::left);
    g.drawText ("Rolle: " + ns::roleNames[(int) proc.effectiveRole()].replace ("Auto (Preset)", "Auto")
                  + "   |   " + pr.category,
                868, 70, 300, 14, Justification::right);

    // sound sections
    for (auto& s : sections[page])
    {
        g.setColour (col::panel);
        g.fillRoundedRectangle (s.area.toFloat(), 6.0f);
        g.setColour (col::dim);
        g.setFont (FontOptions (10.0f, Font::bold));
        g.drawText (s.title, s.area.getX() + 8, s.area.getY() + 2, s.area.getWidth() - 10, 12, Justification::left);
    }
}

void MainView::resized()
{
    category.setBounds (290, 14, 170, 28);
    presetBox.setBounds (466, 14, 250, 28);
    prevBtn.setBounds (720, 14, 28, 28);
    nextBtn.setBounds (752, 14, 28, 28);
    favBtn.setBounds (784, 14, 44, 28);
    randBtn.setBounds (832, 14, 64, 28);
    search.setBounds (902, 14, 150, 28);
    expertBtn.setBounds (1060, 14, 108, 28);

    if (! proc.expertView)
    {
        previewBtn.setBounds (20, 96, 140, 60);
        diceBtn.setBounds (170, 96, 240, 60);
        undoBtn.setBounds (420, 96, 80, 60);
        sKey.setBounds (530, 100, 120, 50);
        sChords.setBounds (660, 100, 190, 50);
        midiTile.setBounds (866, 100, 146, 52);
        wavTile.setBounds (1022, 100, 146, 52);
        patternView.setBounds (20, 172, 1148, 300);
        int x = 115;
        for (auto* k : { &sFilter, &sDensity, &sDrive, &sSpace, &sVolume }) { k->setBounds (x + 15, 516, 160, 186); x += 190; }
        return;
    }

    previewBtn.setBounds (20, 88, 110, 52);
    diceBtn.setBounds (136, 88, 140, 52);
    mutateBtn.setBounds (282, 88, 70, 52);
    undoBtn.setBounds (358, 88, 64, 52);

    int x = 20;
    for (auto* t : { &genOn, &lockSound, &lockKey, &lockRhythm, &lockNotes }) { t->setBounds (x, 162, 78, 26); x += 81; }

    x = 20;
    for (auto* c : { &key, &scale, &groove, &role }) { c->setBounds (x, 196, 100, 46); x += 101; }

    x = 16;
    for (auto* k : { &density, &swing, &octave, &arc, &candy }) { k->setBounds (x, 250, 80, 78); x += 82; }

    patternView.setBounds (440, 88, 728, 172);
    form.setBounds (440, 268, 128, 46);
    harmony.setBounds (572, 268, 108, 46);
    trigger.setBounds (684, 268, 106, 46);
    midiTile.setBounds (796, 270, 182, 44);
    wavTile.setBounds (986, 270, 182, 44);

    pageBtn[0].setBounds (12, 338, 120, 24);
    pageBtn[1].setBounds (136, 338, 170, 24);

    for (auto& l : layout) l.comp->setBounds (l.area);
}
} // namespace ui

// =============================================================================
NachtschichtEditor::NachtschichtEditor (NachtschichtProcessor& p)
    : AudioProcessorEditor (&p), view (p)
{
    addAndMakeVisible (view);
    view.setSize (baseW, baseH);
    setResizable (true, true);
    setResizeLimits (baseW / 2, baseH / 2, baseW * 2, baseH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) baseW / baseH);
    setSize ((int) (baseW * 0.85), (int) (baseH * 0.85));
}

void NachtschichtEditor::resized()
{
    const float s = (float) getWidth() / (float) baseW;
    view.setTransform (juce::AffineTransform::scale (s));
}

juce::AudioProcessorEditor* NachtschichtProcessor::createEditor() { return new NachtschichtEditor (*this); }
