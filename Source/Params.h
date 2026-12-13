#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ns
{
// ----- choice lists -------------------------------------------------------
inline const juce::StringArray waveNames   { "Saw", "Square", "Pulse", "Triangle", "Sine", "Orgel", "Hoover", "Supersaw", "FM", "Sync", "Fold" };
inline const juce::StringArray filterNames { "LP 24", "LP 12", "Bandpass", "Hochpass", "Ladder", "Acid", "Vintage" };
inline const juce::StringArray polyNames   { "Poly", "Mono", "Legato" };
inline const juce::StringArray lfoShapeNames { "Sinus", "Dreieck", "Saege", "Rechteck", "Zufall" };
inline const juce::StringArray lfoTargetNames { "Cutoff", "Pitch", "Lautstaerke", "Pan", "Vokal", "Shape", "Resonanz" };
inline const juce::StringArray modSrcNames { "LFO 1", "LFO 2", "Filter-Env", "Velocity", "Mod-Wheel" };
inline const juce::StringArray triggerNames { "Transport", "Note (Mute)" };
inline const juce::StringArray chordNames { "i (nur Grundton)", "i - VI - VII", "i - iv", "i - VI - III - VII", "i - v - VI - iv", "i - VII - VI - VII" };
inline const juce::StringArray formNames   { "Auto", "2 Takte", "4 Takte", "8 Takte" };
inline const juce::StringArray harmonyNames { "Aus", "Terz", "Quinte", "Oktave", "Terz + Oktave" };
inline const juce::StringArray chorusModeNames { "Modern", "Vintage" };
inline const juce::StringArray delayModeNames { "Digital", "Tape" };
inline const juce::StringArray gatePatternNames { "Offbeat", "16tel", "Trance", "Synkopiert", "Galopp", "Stotter" };
inline constexpr juce::uint16 gatePatterns[] { 0b0100010001000100, 0b1101110111011101, 0b1011011010110110, 0b0110100101101001, 0b1101101101101101, 0b1111000011001100 };
inline const juce::StringArray syncNames   { "1/32", "1/16", "1/16 T", "1/8", "1/8 T", "1/8 P", "1/4", "1/4 T", "1/4 P", "1/2", "1 Takt", "2 Takte", "4 Takte" };
inline constexpr double syncBeats[]        { 0.125, 0.25, 1.0 / 6.0, 0.5, 1.0 / 3.0, 0.75, 1.0, 2.0 / 3.0, 1.5, 2.0, 4.0, 8.0, 16.0 };
inline const juce::StringArray keyNames    { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "H" };
inline const juce::StringArray scaleNames  { "Moll", "Dorisch", "Phrygisch", "Harmonisch Moll", "Moll Pentatonik", "Dur", "Mixolydisch" };
inline const juce::StringArray grooveNames { "Gerade", "House Swing", "MPC 58%", "Offbeat", "Synkopiert", "Rolling" };
inline const juce::StringArray roleNames   { "Auto (Preset)", "Bass", "Chords", "Stabs", "Pluck", "Lead", "Pad", "Arp", "FX", "Perc" };

enum class Role { Bass = 1, Chords, Stabs, Pluck, Lead, Pad, Arp, FX, Perc };

// ----- snapshot of all sound parameters (real values, macros applied) -------
struct SoundParams
{
    int   osc1Wave = 0, osc2Wave = 0;
    float osc2Semi = 0, osc2Detune = 7, oscMix = 0.5f, subLevel = 0, noiseLevel = 0, pulseWidth = 0.5f;
    int   unison = 1;
    float uniDetune = 0.2f, uniWidth = 0.5f;
    float vowel = 0, formant = 0;
    float shape = 0.3f; int fmRatio = 2;
    float pEnvAmt = 0, pEnvDecay = 0.1f, drift = 0.15f;

    int   filterType = 0;
    float cutoff = 2000, reso = 0.2f, envAmt = 0.3f, drive = 0.1f, keyTrack = 0.3f;
    float fA = 0.001f, fD = 0.3f, fS = 0.0f, fR = 0.2f;
    float aA = 0.002f, aD = 0.3f, aS = 0.8f, aR = 0.2f;

    int   polyMode = 0;
    float glide = 0.0f, accent = 0.5f, velSens = 0.5f;

    int   lfoRate = 3, lfoShape = 0, lfoTarget = 0;
    float lfoDepth = 0;
    int   lfo2Rate = 10, lfo2Shape = 0, lfo2Target = 0;
    float lfo2Depth = 0;
    int   mSrc[2] { 3, 0 }, mDst[2] { 0, 0 };
    float mAmt[2] { 0, 0 };
    int   chorusMode = 0, delayMode = 0, gatePattern = 0;
    float gate = 0;

    float sat = 0, crush = 0, chorus = 0, delayMix = 0, delayFb = 0.35f, reverbMix = 0, reverbSize = 0.6f, pump = 0, width = 1.0f, volume = -6.0f;
    int   delayTime = 5;
    bool  autoFx = true;
};

struct GenParams
{
    bool  on = true;
    int   key = 9, scale = 0, groove = 1, role = 0, octave = 0;
    float density = 0.5f, swing = 0.1f;
    int   form = 0, harmony = 0, trigger = 1, chords = 1;
    float arc = 0.0f, candy = 0.0f;
};

juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
SoundParams readSound (juce::AudioProcessorValueTreeState&);
GenParams   readGen   (juce::AudioProcessorValueTreeState&);

/** All sound parameter IDs (these are what presets store). */
const juce::StringArray& soundParamIds();
} // namespace ns
