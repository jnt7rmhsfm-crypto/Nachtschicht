// Loads the finished plugin file like a host does. Usage: nb2_plugin_tests <plugin file> [other plugin file for the ID check]
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>
using namespace juce;

static int failed = 0;
static void check (bool ok, const char* what) { printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++failed; }

struct Head : AudioPlayHead
{
    double ppq = 0, bpm = 128, error = 0; bool playing = true; mutable Random dice { 3 };
    Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setPpqPosition (ppq + error * (2 * dice.nextDouble() - 1)); i.setBpm (bpm); i.setIsPlaying (playing); i.setTimeSignature (TimeSignature { 4, 4 }); return i; }
};

static AudioProcessorParameter* param (AudioPluginInstance& p, const String& name) { for (auto* q : p.getParameters()) if (q->getName (64) == name) return q; return nullptr; }
static void set (AudioPluginInstance& p, const String& name, float v) { if (auto* q = param (p, name)) q->setValueNotifyingHost (v); else { printf ("      no parameter %s\n", name.toRawUTF8()); ++failed; } }

static std::unique_ptr<AudioPluginInstance> load (AudioPluginFormatManager& f, const String& path, PluginDescription* d = nullptr)
{
    OwnedArray<PluginDescription> found;
    for (auto* fmt : f.getFormats()) if (fmt->fileMightContainThisPluginType (path)) fmt->findAllTypesForFile (found, path);
    if (found.isEmpty()) { printf ("      nothing found in %s\n", path.toRawUTF8()); return nullptr; }
    String err; auto p = f.createPluginInstance (*found[0], 48000, 512, err);
    if (p == nullptr) printf ("      %s\n", err.toRawUTF8());
    if (d != nullptr) *d = *found[0];
    return p;
}

/** Plays from a song position and returns the left channel. */
static std::vector<float> play (AudioPluginInstance& p, double from, double seconds, int block = 512, double sr = 48000, int noteAt = -1, bool prepare = true, double error = 0)
{
    Head h; h.ppq = from; h.error = error; p.setPlayHead (&h);
    if (prepare) { p.releaseResources(); p.setRateAndBufferSizeDetails (sr, block); p.prepareToPlay (sr, block); }
    std::vector<float> out; AudioBuffer<float> b (jmax (2, p.getTotalNumOutputChannels()), block);
    for (int done = 0, i = 0; done < (int) (seconds * sr); done += block, ++i)
    {
        MidiBuffer m; if (i == noteAt) m.addEvent (MidiMessage::noteOn (1, 45, 0.9f), 0);
        b.clear(); p.processBlock (b, m); out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + block);
        h.ppq += block * h.bpm / 60 / sr;
    }
    p.setPlayHead (nullptr);
    return out;
}
static bool good (const std::vector<float>& v) { for (auto x : v) if (! std::isfinite (x) || std::abs (x) > 1.001f) return false; return true; }
static double level (const std::vector<float>& v) { double s = 0; for (auto x : v) s += (double) x * x; return std::sqrt (s / (double) v.size()); }

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    AudioPluginFormatManager f; f.addDefaultFormats();
    PluginDescription d; auto p = load (f, File::getCurrentWorkingDirectory().getChildFile (String (argv[1])).getFullPathName(), &d);
    check (p != nullptr, "plugin loads"); if (p == nullptr) return 1;
    printf ("      %s, %s, id %s, %d parameters\n", d.name.toRawUTF8(), d.pluginFormatName.toRawUTF8(), d.createIdentifierString().toRawUTF8(), p->getParameters().size());
    check (d.name == "Nachtbass Studio", "name is Nachtbass Studio");
    if (argc > 2)
    {
        PluginDescription o; auto old = load (f, File::getCurrentWorkingDirectory().getChildFile (String (argv[2])).getFullPathName(), &o);
        check (old != nullptr && o.uniqueId != d.uniqueId && o.name != d.name, "the old Nachtbass loads next to it, with another ID and name");
        if (old != nullptr)
        {
            printf ("      old: %s, id %s\n", o.name.toRawUTF8(), o.createIdentifierString().toRawUTF8());
            set (*p, "Cutoff", 0.3f); play (*p, 0, 0.1); MemoryBlock s, before, after; old->getStateInformation (s); p->getStateInformation (before);
            p->setStateInformation (s.getData(), (int) s.getSize()); play (*p, 0, 0.1);
            check (std::abs (param (*p, "Cutoff")->getValue() - 0.3f) < 0.001f, "a state of the old Nachtbass is ignored"); set (*p, "Cutoff", 0.5f);
            const auto x = play (*old, 0, 1, 512, 48000, 0), y = play (*p, 0, 1, 512, 48000, 0);
            check (level (x) > 0.001 && level (y) > 0.001 && good (x) && good (y), "old and new play in the same host");
        }
    }
    check (level (play (*p, 0, 1)) == 0, "silent without a note");
    set (*p, "Start", 1);
    const auto a = play (*p, 0, 4), b = play (*p, 0, 4);
    check (level (a) > 0.01 && good (a), "plays with the song"); check (a == b, "two runs are identical");
    const auto moved = play (*p, 32, 4); double diff = 0; for (size_t i = 0; i < a.size(); ++i) diff = jmax (diff, (double) std::abs (a[i] - moved[i]));
    check (diff < 0.001, "bar 9 sounds like bar 1");
    play (*p, 0, 1.3); const auto jumped = play (*p, 18.0, 2, 512, 48000, -1, false), fresh = play (*p, 18.0, 2);
    check (std::abs (20 * std::log10 (level (jumped) / level (fresh))) < 0.5, "after a jump to bar 5.3 it plays what belongs there");

    // a click is a level change where the clean version has none: compare 100 ms windows
    const auto rough = play (*p, 0, 8, 512, 48000, -1, true, 0.03), clean = play (*p, 0, 8); int cut = 0;
    for (size_t i = 0; i + 4800 < clean.size(); i += 4800)
    {
        const std::vector<float> c (clean.begin() + (long) i, clean.begin() + (long) i + 4800), q (rough.begin() + (long) i, rough.begin() + (long) i + 4800);
        if (level (c) > 0.03 && level (q) < 0.5 * level (c)) ++cut;
    }
    printf ("      notes cut by position errors: %d\n", cut);
    check (cut == 0, "inexact host position does not cut notes");

    bool ok = true;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) for (int block : { 32, 333, 1024 }) for (int type = 0; type < 6; ++type)
    { set (*p, "Filter", (float) type / 5); set (*p, "Resonance", 1); set (*p, "Cutoff", type % 2 ? 1.0f : 0.95f); ok &= good (play (*p, 0, 0.7, block, sr)); }
    check (ok, "all six filters wide open: finite output at 3 sample rates and 3 block sizes");

    Random r (5); ok = true;
    for (int i = 0; i < 150; ++i)
    {
        for (auto* q : p->getParameters()) if (q->getName (64) != "Start" && q->getName (64) != "Mode" && ! q->getName (64).containsIgnoreCase ("bypass") && ! q->getName (64).startsWith ("MIDI CC")) q->setValueNotifyingHost (r.nextFloat());
        ok &= good (play (*p, r.nextInt (64), 0.15, 256, 48000, -1, false));
    }
    check (ok, "150 random settings of all parameters during playback: finite output");

    MemoryBlock s; p->getStateInformation (s);
    auto q = load (f, File::getCurrentWorkingDirectory().getChildFile (String (argv[1])).getFullPathName()); q->setStateInformation (s.getData(), (int) s.getSize());
    const auto x = play (*p, 0, 2), y = play (*q, 0, 2); int off = 0;
    for (int i = 0; i < p->getParameters().size(); ++i) off += p->getParameters()[i]->getCurrentValueAsText() != q->getParameters()[i]->getCurrentValueAsText();   // as shown: list entries snap to their step
    double far = 0; for (size_t i = 0; i < x.size(); ++i) far = jmax (far, (double) std::abs (x[i] - y[i]));
    printf ("      %d parameters differ, largest sample difference %.7f, level %.3f and %.3f\n", off, far, level (x), level (y));
    check (off == 0 && x == y, "saved and loaded: same parameters, same sound");
    std::unique_ptr<AudioProcessorEditor> ed (p->createEditorIfNeeded()); check (ed != nullptr && ed->getWidth() > 100, "window opens"); ed = nullptr;
    printf ("%s\n", failed ? "FAILED" : "all tests passed");
    return failed != 0;
}
