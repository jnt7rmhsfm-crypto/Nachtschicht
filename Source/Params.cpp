#include "Params.h"

namespace ns
{
using namespace juce;
using APF = AudioParameterFloat;
using APC = AudioParameterChoice;
using APB = AudioParameterBool;
using API = AudioParameterInt;

static NormalisableRange<float> skewed (float lo, float hi, float centre)
{
    NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (centre);
    return r;
}

const StringArray& soundParamIds()
{
    static const StringArray ids {
        "osc1Wave", "osc2Wave", "osc2Semi", "osc2Detune", "oscMix", "subLevel", "noiseLevel", "pulseWidth",
        "unison", "uniDetune", "uniWidth", "vowel", "formant", "shape", "fmRatio", "pEnvAmt", "pEnvDecay", "drift",
        "filterType", "cutoff", "reso", "envAmt", "drive", "keyTrack", "fA", "fD", "fS", "fR",
        "aA", "aD", "aS", "aR", "polyMode", "glide", "accent", "velSens",
        "lfoRate", "lfoShape", "lfoTarget", "lfoDepth", "lfo2Rate", "lfo2Shape", "lfo2Target", "lfo2Depth",
        "m1Src", "m1Dst", "m1Amt", "m2Src", "m2Dst", "m2Amt", "chorusMode", "delayMode", "gate", "gatePattern", "autoFx",
        "sat", "crush", "chorus", "delayMix", "delayTime", "delayFb", "reverbMix", "reverbSize", "pump", "width", "volume" };
    return ids;
}

AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto f = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, const char* label = "")
    { p.push_back (std::make_unique<APF> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withLabel (label))); };
    auto c = [&] (const char* id, const char* name, const StringArray& items, int def)
    { p.push_back (std::make_unique<APC> (ParameterID { id, 1 }, name, items, def)); };
    auto b = [&] (const char* id, const char* name, bool def)
    { p.push_back (std::make_unique<APB> (ParameterID { id, 1 }, name, def)); };
    auto i = [&] (const char* id, const char* name, int lo, int hi, int def)
    { p.push_back (std::make_unique<API> (ParameterID { id, 1 }, name, lo, hi, def)); };

    // Oscillators
    c ("osc1Wave", "Osc 1 Welle", waveNames, 0);
    c ("osc2Wave", "Osc 2 Welle", waveNames, 1);
    i ("osc2Semi", "Osc 2 Halbton", -24, 24, 0);
    f ("osc2Detune", "Osc 2 Detune", { 0.0f, 50.0f }, 7.0f, "ct");
    f ("oscMix", "Osc Mix", { 0.0f, 1.0f }, 0.4f);
    f ("subLevel", "Sub", { 0.0f, 1.0f }, 0.3f);
    f ("noiseLevel", "Noise", { 0.0f, 1.0f }, 0.0f);
    f ("pulseWidth", "Pulsbreite", { 0.05f, 0.95f }, 0.5f);
    i ("unison", "Unison", 1, 7, 1);
    f ("uniDetune", "Unison Detune", { 0.0f, 1.0f }, 0.25f);
    f ("uniWidth", "Unison Breite", { 0.0f, 1.0f }, 0.6f);
    f ("vowel", "Vokal", { 0.0f, 1.0f }, 0.0f);
    f ("formant", "Formant Mix", { 0.0f, 1.0f }, 0.0f);
    f ("shape", "Shape", { 0.0f, 1.0f }, 0.3f);
    i ("fmRatio", "FM Ratio", 1, 8, 2);
    f ("pEnvAmt", "Pitch Env", { -24.0f, 24.0f }, 0.0f, "st");
    f ("pEnvDecay", "Pitch Decay", skewed (0.005f, 2.0f, 0.15f), 0.1f, "s");
    f ("drift", "Analog Drift", { 0.0f, 1.0f }, 0.15f);

    // Filter
    c ("filterType", "Filter Typ", filterNames, 0);
    f ("cutoff", "Cutoff", skewed (20.0f, 20000.0f, 1000.0f), 1800.0f, "Hz");
    f ("reso", "Resonanz", { 0.0f, 1.0f }, 0.25f);
    f ("envAmt", "Filter Env", { -1.0f, 1.0f }, 0.35f);
    f ("drive", "Drive", { 0.0f, 1.0f }, 0.15f);
    f ("keyTrack", "Key Track", { 0.0f, 1.0f }, 0.3f);
    f ("fA", "Filter Attack", skewed (0.001f, 5.0f, 0.3f), 0.002f, "s");
    f ("fD", "Filter Decay", skewed (0.005f, 5.0f, 0.5f), 0.35f, "s");
    f ("fS", "Filter Sustain", { 0.0f, 1.0f }, 0.1f);
    f ("fR", "Filter Release", skewed (0.005f, 8.0f, 0.5f), 0.25f, "s");

    // Amp
    f ("aA", "Attack", skewed (0.001f, 5.0f, 0.3f), 0.002f, "s");
    f ("aD", "Decay", skewed (0.005f, 5.0f, 0.5f), 0.4f, "s");
    f ("aS", "Sustain", { 0.0f, 1.0f }, 0.7f);
    f ("aR", "Release", skewed (0.005f, 8.0f, 0.5f), 0.2f, "s");

    c ("polyMode", "Stimmen", polyNames, 0);
    f ("glide", "Glide", skewed (0.0f, 1.0f, 0.15f), 0.0f, "s");
    f ("accent", "Akzent", { 0.0f, 1.0f }, 0.5f);
    f ("velSens", "Velocity", { 0.0f, 1.0f }, 0.5f);

    // LFO
    c ("lfoRate", "LFO Rate", syncNames, 3);
    c ("lfoShape", "LFO Form", lfoShapeNames, 0);
    c ("lfoTarget", "LFO Ziel", lfoTargetNames, 0);
    f ("lfoDepth", "LFO Tiefe", { 0.0f, 1.0f }, 0.0f);
    c ("lfo2Rate", "LFO 2 Rate", syncNames, 10);
    c ("lfo2Shape", "LFO 2 Form", lfoShapeNames, 0);
    c ("lfo2Target", "LFO 2 Ziel", lfoTargetNames, 0);
    f ("lfo2Depth", "LFO 2 Tiefe", { 0.0f, 1.0f }, 0.0f);
    c ("m1Src", "Mod 1 Quelle", modSrcNames, 3);
    c ("m1Dst", "Mod 1 Ziel", lfoTargetNames, 0);
    f ("m1Amt", "Mod 1 Menge", { -1.0f, 1.0f }, 0.0f, "%");
    c ("m2Src", "Mod 2 Quelle", modSrcNames, 4);
    c ("m2Dst", "Mod 2 Ziel", lfoTargetNames, 0);
    f ("m2Amt", "Mod 2 Menge", { -1.0f, 1.0f }, 0.0f, "%");

    // FX
    f ("sat", "Saettigung", { 0.0f, 1.0f }, 0.1f);
    f ("crush", "Bitcrush", { 0.0f, 1.0f }, 0.0f);
    f ("chorus", "Chorus", { 0.0f, 1.0f }, 0.0f);
    f ("delayMix", "Delay", { 0.0f, 1.0f }, 0.15f);
    c ("delayTime", "Delay Zeit", syncNames, 5);
    f ("delayFb", "Delay Feedback", { 0.0f, 0.95f }, 0.35f);
    f ("reverbMix", "Hall", { 0.0f, 1.0f }, 0.15f);
    f ("reverbSize", "Hall Groesse", { 0.0f, 1.0f }, 0.6f);
    f ("pump", "Sidechain", { 0.0f, 1.0f }, 0.0f);
    c ("chorusMode", "Chorus Typ", chorusModeNames, 0);
    c ("delayMode", "Delay Typ", delayModeNames, 0);
    c ("autoFx", "Auto-FX", StringArray { "Aus", "An" }, 1);
    f ("gate", "Gate", { 0.0f, 1.0f }, 0.0f);
    c ("gatePattern", "Gate Muster", gatePatternNames, 0);
    f ("width", "Breite", { 0.0f, 2.0f }, 1.0f);
    f ("volume", "Lautstaerke", { -36.0f, 6.0f }, -6.0f, "dB");

    // Macros
    f ("mDark", "Makro Dark", { 0.0f, 1.0f }, 0.0f);
    f ("mGrit", "Makro Grit", { 0.0f, 1.0f }, 0.0f);
    f ("mSpace", "Makro Space", { 0.0f, 1.0f }, 0.0f);
    f ("mMove", "Makro Movement", { 0.0f, 1.0f }, 0.0f);

    // Generator
    b ("genOn", "Generator an", true);
    c ("key", "Tonart", keyNames, 9);
    c ("scale", "Skala", scaleNames, 0);
    c ("groove", "Groove", grooveNames, 1);
    c ("role", "Rolle", roleNames, 0);
    i ("octave", "Oktave", -2, 2, 0);
    f ("density", "Dichte", { 0.0f, 1.0f }, 0.45f);
    f ("swing", "Swing", { 0.0f, 0.6f }, 0.12f, "%");
    c ("form", "Form", formNames, 0);
    c ("chords", "Akkordfolge", chordNames, 1);
    c ("trigger", "Start", triggerNames, 1);
    c ("harmony", "Zweite Stimme", harmonyNames, 0);
    f ("arc", "Spannung", { 0.0f, 1.0f }, 0.3f);
    f ("candy", "Ear Candy", { 0.0f, 1.0f }, 0.4f);
    b ("lockSound", "Sound sperren", true);
    b ("lockKey", "Tonart sperren", true);
    b ("lockRhythm", "Rhythmus sperren", false);
    b ("lockNotes", "Toene sperren", false);

    return { p.begin(), p.end() };
}

static float v (AudioProcessorValueTreeState& s, const char* id) { return s.getRawParameterValue (id)->load(); }

SoundParams readSound (AudioProcessorValueTreeState& s)
{
    SoundParams p;
    p.osc1Wave = (int) v (s, "osc1Wave");  p.osc2Wave = (int) v (s, "osc2Wave");
    p.osc2Semi = v (s, "osc2Semi");        p.osc2Detune = v (s, "osc2Detune");
    p.oscMix = v (s, "oscMix");            p.subLevel = v (s, "subLevel");
    p.noiseLevel = v (s, "noiseLevel");    p.pulseWidth = v (s, "pulseWidth");
    p.unison = (int) v (s, "unison");      p.uniDetune = v (s, "uniDetune");  p.uniWidth = v (s, "uniWidth");
    p.vowel = v (s, "vowel");              p.formant = v (s, "formant");
    p.shape = v (s, "shape"); p.fmRatio = (int) v (s, "fmRatio");
    p.pEnvAmt = v (s, "pEnvAmt"); p.pEnvDecay = v (s, "pEnvDecay"); p.drift = v (s, "drift");
    p.lfo2Rate = (int) v (s, "lfo2Rate"); p.lfo2Shape = (int) v (s, "lfo2Shape"); p.lfo2Target = (int) v (s, "lfo2Target"); p.lfo2Depth = v (s, "lfo2Depth");
    p.mSrc[0] = (int) v (s, "m1Src"); p.mDst[0] = (int) v (s, "m1Dst"); p.mAmt[0] = v (s, "m1Amt");
    p.mSrc[1] = (int) v (s, "m2Src"); p.mDst[1] = (int) v (s, "m2Dst"); p.mAmt[1] = v (s, "m2Amt");
    p.chorusMode = (int) v (s, "chorusMode"); p.delayMode = (int) v (s, "delayMode"); p.autoFx = v (s, "autoFx") > 0.5f;
    p.gate = v (s, "gate"); p.gatePattern = (int) v (s, "gatePattern");
    p.filterType = (int) v (s, "filterType");
    p.cutoff = v (s, "cutoff"); p.reso = v (s, "reso"); p.envAmt = v (s, "envAmt"); p.drive = v (s, "drive"); p.keyTrack = v (s, "keyTrack");
    p.fA = v (s, "fA"); p.fD = v (s, "fD"); p.fS = v (s, "fS"); p.fR = v (s, "fR");
    p.aA = v (s, "aA"); p.aD = v (s, "aD"); p.aS = v (s, "aS"); p.aR = v (s, "aR");
    p.polyMode = (int) v (s, "polyMode"); p.glide = v (s, "glide"); p.accent = v (s, "accent"); p.velSens = v (s, "velSens");
    p.lfoRate = (int) v (s, "lfoRate"); p.lfoShape = (int) v (s, "lfoShape"); p.lfoTarget = (int) v (s, "lfoTarget"); p.lfoDepth = v (s, "lfoDepth");
    p.sat = v (s, "sat"); p.crush = v (s, "crush"); p.chorus = v (s, "chorus");
    p.delayMix = v (s, "delayMix"); p.delayTime = (int) v (s, "delayTime"); p.delayFb = v (s, "delayFb");
    p.reverbMix = v (s, "reverbMix"); p.reverbSize = v (s, "reverbSize"); p.pump = v (s, "pump");
    p.width = v (s, "width"); p.volume = v (s, "volume");

    // ---- Macros: musical shortcuts that push several parameters at once ----
    const float dark = v (s, "mDark"), grit = v (s, "mGrit"), space = v (s, "mSpace"), move = v (s, "mMove");
    p.cutoff   = jlimit (20.0f, 20000.0f, p.cutoff * std::pow (0.25f, dark));
    p.subLevel = jlimit (0.0f, 1.0f, p.subLevel + dark * 0.3f);
    p.reso     = jlimit (0.0f, 1.0f, p.reso + dark * 0.1f);

    p.drive    = jlimit (0.0f, 1.0f, p.drive + grit * 0.6f);
    p.sat      = jlimit (0.0f, 1.0f, p.sat + grit * 0.6f);
    p.crush    = jlimit (0.0f, 1.0f, p.crush + grit * 0.25f);

    p.reverbMix  = jlimit (0.0f, 1.0f, p.reverbMix + space * 0.45f);
    p.reverbSize = jlimit (0.0f, 1.0f, p.reverbSize + space * 0.3f);
    p.delayMix   = jlimit (0.0f, 1.0f, p.delayMix + space * 0.3f);
    p.width      = jlimit (0.0f, 2.0f, p.width + space * 0.6f);

    p.lfoDepth = jlimit (0.0f, 1.0f, p.lfoDepth + move * 0.5f);
    p.envAmt   = jlimit (-1.0f, 1.0f, p.envAmt + move * 0.35f);
    p.chorus   = jlimit (0.0f, 1.0f, p.chorus + move * 0.4f);
    return p;
}

GenParams readGen (AudioProcessorValueTreeState& s)
{
    GenParams g;
    g.on = v (s, "genOn") > 0.5f;
    g.key = (int) v (s, "key"); g.scale = (int) v (s, "scale"); g.groove = (int) v (s, "groove");
    g.role = (int) v (s, "role"); g.octave = (int) v (s, "octave");
    g.density = v (s, "density"); g.swing = v (s, "swing");
    g.form = (int) v (s, "form"); g.harmony = (int) v (s, "harmony"); g.trigger = (int) v (s, "trigger"); g.chords = (int) v (s, "chords");
    g.arc = v (s, "arc"); g.candy = v (s, "candy");
    return g;
}
} // namespace ns
