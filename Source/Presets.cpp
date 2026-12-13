#include "Presets.h"
#include "PresetTrims.h"
#include "Pattern.h"

namespace ns
{
using V = std::map<juce::String, float>;

namespace
{
// wave: 0 Saw 1 Square 2 Pulse 3 Triangle 4 Sine 5 Orgel 6 Hoover
// filter: 0 LP24 1 LP12 2 BP 3 HP     poly: 0 Poly 1 Mono 2 Legato
// sync: 0 1/32 1 1/16 2 1/16T 3 1/8 4 1/8T 5 1/8P 6 1/4 7 1/4T 8 1/4P 9 1/2 10 1 Takt 11 2 Takte 12 4 Takte
// lfo target: 0 Cutoff 1 Pitch 2 Vol 3 Pan 4 Vokal       lfo shape: 0 Sin 1 Tri 2 Saw 3 Sqr 4 S&H

struct Arche { const char* name; const char* cat; Role role; V v; int style = 0; };

std::vector<Arche> archetypes()
{
    return {
        // ---------------- Bass ----------------
        { "Sub Pressure", "Bass", Role::Bass, { {"osc1Wave",4},{"oscMix",0},{"subLevel",0.5f},{"cutoff",300},{"reso",0.1f},{"envAmt",0.1f},{"aD",0.5f},{"aS",0.9f},{"aR",0.08f},{"sat",0.2f},{"polyMode",1},{"delayMix",0},{"reverbMix",0} } },
        { "Rolling Tech", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",-12},{"oscMix",0.3f},{"subLevel",0.4f},{"cutoff",260},{"reso",0.35f},{"envAmt",0.55f},{"fD",0.18f},{"fS",0},{"aD",0.25f},{"aS",0.5f},{"aR",0.05f},{"drive",0.25f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Filtered House", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",10},{"oscMix",0.5f},{"subLevel",0.35f},{"cutoff",420},{"reso",0.3f},{"envAmt",0.45f},{"fD",0.25f},{"aS",0.7f},{"aR",0.08f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Reese Night", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",25},{"unison",3},{"uniDetune",0.35f},{"cutoff",700},{"reso",0.15f},{"envAmt",0.1f},{"aS",1},{"aR",0.15f},{"polyMode",2},{"subLevel",0.35f},{"chorus",0.1f},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Acid Line", "Bass", Role::Bass, { {"osc1Wave",0},{"oscMix",0},{"subLevel",0.1f},{"cutoff",380},{"reso",0.78f},{"envAmt",0.65f},{"fD",0.2f},{"fS",0},{"accent",0.8f},{"polyMode",2},{"glide",0.06f},{"drive",0.35f},{"delayMix",0.12f},{"reverbMix",0.05f} } },
        { "Offbeat Donk", "Bass", Role::Bass, { {"osc1Wave",1},{"osc2Wave",4},{"osc2Semi",12},{"oscMix",0.3f},{"cutoff",900},{"reso",0.45f},{"envAmt",0.5f},{"fD",0.09f},{"aD",0.14f},{"aS",0},{"aR",0.05f},{"subLevel",0.3f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Organ Bass", "Bass", Role::Bass, { {"osc1Wave",5},{"osc2Wave",4},{"oscMix",0.3f},{"cutoff",1500},{"reso",0.1f},{"envAmt",0.2f},{"aD",0.3f},{"aS",0.6f},{"aR",0.06f},{"subLevel",0.3f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Wobble Low", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",1},{"cutoff",300},{"reso",0.4f},{"lfoTarget",0},{"lfoRate",3},{"lfoDepth",0.45f},{"subLevel",0.4f},{"aS",1},{"aR",0.08f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Pluck Bass", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",3},{"cutoff",350},{"envAmt",0.7f},{"fD",0.12f},{"fS",0},{"aD",0.22f},{"aS",0},{"aR",0.06f},{"reso",0.3f},{"subLevel",0.3f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Hoover Bass", "Bass", Role::Bass, { {"osc1Wave",6},{"oscMix",0},{"cutoff",800},{"reso",0.2f},{"unison",3},{"uniDetune",0.3f},{"subLevel",0.3f},{"sat",0.25f},{"aS",0.9f},{"polyMode",2},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Deep Sine Bounce", "Bass", Role::Bass, { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.2f},{"cutoff",1200},{"aD",0.18f},{"aS",0.2f},{"aR",0.05f},{"subLevel",0.2f},{"pump",0.3f},{"polyMode",1},{"delayMix",0},{"reverbMix",0} } },
        { "Grit Saw Bass", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.3f},{"osc2Semi",-12},{"cutoff",500},{"reso",0.3f},{"drive",0.6f},{"sat",0.35f},{"envAmt",0.35f},{"fD",0.15f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },
        { "Talking Bass", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",-12},{"formant",0.7f},{"vowel",0.5f},{"lfoTarget",4},{"lfoRate",3},{"lfoDepth",0.5f},{"cutoff",2000},{"subLevel",0.4f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.05f} } },

        // ---------------- Orgel & Piano ----------------
        { "90s House Organ", "Orgel & Piano", Role::Stabs, { {"osc1Wave",5},{"osc2Wave",5},{"osc2Semi",12},{"oscMix",0.25f},{"filterType",1},{"cutoff",5000},{"reso",0},{"envAmt",0},{"aD",0.35f},{"aS",0.4f},{"aR",0.12f},{"chorus",0.15f},{"reverbMix",0.15f},{"subLevel",0} } },
        { "Organ Stab Short", "Orgel & Piano", Role::Stabs, { {"osc1Wave",5},{"oscMix",0},{"cutoff",3500},{"envAmt",0.1f},{"aD",0.16f},{"aS",0},{"aR",0.08f},{"reverbMix",0.2f},{"delayMix",0.15f},{"subLevel",0} } },
        { "House Piano", "Orgel & Piano", Role::Chords, { {"osc1Wave",3},{"osc2Wave",1},{"osc2Semi",12},{"oscMix",0.2f},{"cutoff",3000},{"envAmt",0.35f},{"fD",0.4f},{"aD",1.2f},{"aS",0},{"aR",0.3f},{"keyTrack",0.5f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "E-Piano Night", "Orgel & Piano", Role::Chords, { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",24},{"oscMix",0.15f},{"cutoff",2500},{"envAmt",0.1f},{"aD",1.5f},{"aS",0.2f},{"aR",0.4f},{"chorus",0.3f},{"reverbMix",0.25f},{"lfoTarget",2},{"lfoRate",6},{"lfoDepth",0.15f},{"subLevel",0} } },
        { "Dub Organ", "Orgel & Piano", Role::Stabs, { {"osc1Wave",5},{"oscMix",0},{"cutoff",1800},{"delayMix",0.35f},{"delayFb",0.55f},{"delayTime",5},{"reverbMix",0.3f},{"aD",0.2f},{"aS",0},{"aR",0.1f},{"subLevel",0} } },

        // ---------------- Chords ----------------
        { "Deep m9", "Chords", Role::Chords, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",12},{"unison",3},{"cutoff",1400},{"envAmt",0.25f},{"fD",0.5f},{"aA",0.005f},{"aD",0.9f},{"aS",0.3f},{"aR",0.35f},{"reverbMix",0.3f},{"chorus",0.2f},{"subLevel",0} } },
        { "Warm Keys", "Chords", Role::Chords, { {"osc1Wave",3},{"osc2Wave",0},{"oscMix",0.3f},{"cutoff",2200},{"aD",0.8f},{"aS",0.4f},{"aR",0.3f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "Dusty Chords", "Chords", Role::Chords, { {"osc1Wave",0},{"osc2Wave",2},{"cutoff",1600},{"crush",0.15f},{"sat",0.2f},{"aD",0.6f},{"aS",0.3f},{"reverbMix",0.25f},{"subLevel",0} } },
        { "Night Drive Chords", "Chords", Role::Chords, { {"osc1Wave",0},{"oscMix",0},{"unison",5},{"uniDetune",0.3f},{"cutoff",1100},{"reso",0.2f},{"pump",0.5f},{"reverbMix",0.3f},{"aS",0.6f},{"subLevel",0} } },
        { "Glass Chords", "Chords", Role::Chords, { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",12},{"cutoff",6000},{"aD",0.7f},{"aS",0.1f},{"reverbMix",0.35f},{"delayMix",0.15f},{"subLevel",0} } },

        // ---------------- Stabs ----------------
        { "Deep House Stab", "Stabs", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",8},{"cutoff",1100},{"reso",0.35f},{"envAmt",0.55f},{"fD",0.12f},{"fS",0},{"aD",0.25f},{"aS",0},{"aR",0.15f},{"reverbMix",0.25f},{"delayMix",0.2f},{"subLevel",0} } },
        { "Dub Chord Stab", "Stabs", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",1},{"cutoff",900},{"envAmt",0.5f},{"fD",0.1f},{"fS",0},{"aD",0.2f},{"aS",0},{"aR",0.1f},{"delayMix",0.4f},{"delayFb",0.6f},{"delayTime",5},{"reverbMix",0.35f},{"subLevel",0} } },
        { "Filter Stab", "Stabs", Role::Stabs, { {"osc1Wave",2},{"pulseWidth",0.35f},{"osc2Wave",0},{"cutoff",600},{"reso",0.55f},{"envAmt",0.7f},{"fD",0.08f},{"fS",0},{"aD",0.16f},{"aS",0},{"subLevel",0} } },
        { "Minimal Blip", "Stabs", Role::Stabs, { {"osc1Wave",1},{"oscMix",0},{"filterType",2},{"cutoff",1200},{"reso",0.5f},{"envAmt",0.4f},{"fD",0.06f},{"aD",0.09f},{"aS",0},{"aR",0.05f},{"delayMix",0.25f},{"subLevel",0} } },

        // ---------------- Plucks ----------------
        { "Dark Pluck", "Plucks", Role::Pluck, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",12},{"oscMix",0.2f},{"cutoff",500},{"reso",0.35f},{"envAmt",0.7f},{"fD",0.14f},{"fS",0},{"aD",0.3f},{"aS",0},{"aR",0.2f},{"reverbMix",0.25f},{"delayMix",0.2f},{"subLevel",0} } },
        { "Marimba Night", "Plucks", Role::Pluck, { {"osc1Wave",4},{"osc2Wave",4},{"osc2Semi",24},{"oscMix",0.25f},{"cutoff",4000},{"envAmt",0},{"aD",0.35f},{"aS",0},{"aR",0.15f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "Glass Pluck", "Plucks", Role::Pluck, { {"osc1Wave",3},{"osc2Wave",4},{"osc2Semi",19},{"oscMix",0.3f},{"cutoff",5000},{"aD",0.4f},{"aS",0},{"reverbMix",0.35f},{"delayMix",0.25f},{"subLevel",0} } },
        { "Mallet Pluck", "Plucks", Role::Pluck, { {"osc1Wave",1},{"osc2Wave",4},{"osc2Semi",12},{"filterType",1},{"cutoff",1500},{"envAmt",0.5f},{"fD",0.1f},{"aD",0.25f},{"aS",0},{"subLevel",0} } },
        { "Long Pluck", "Plucks", Role::Pluck, { {"osc1Wave",0},{"oscMix",0},{"unison",3},{"cutoff",900},{"envAmt",0.55f},{"fD",0.5f},{"fS",0},{"aD",1.0f},{"aS",0},{"aR",0.5f},{"reverbMix",0.3f},{"delayMix",0.25f},{"subLevel",0} } },
        { "Rubber Pluck", "Plucks", Role::Pluck, { {"osc1Wave",2},{"pulseWidth",0.25f},{"oscMix",0},{"cutoff",400},{"reso",0.6f},{"envAmt",0.75f},{"fD",0.1f},{"fS",0},{"aD",0.2f},{"aS",0},{"sat",0.2f},{"subLevel",0} } },

        // ---------------- Vocal ----------------
        { "Vox Ah", "Vocal", Role::Pad, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",8},{"unison",3},{"formant",0.9f},{"vowel",0},{"cutoff",4000},{"envAmt",0},{"aA",0.05f},{"aD",0.5f},{"aS",0.7f},{"aR",0.3f},{"reverbMix",0.3f},{"chorus",0.2f},{"subLevel",0} } },
        { "Vox Oh Stab", "Vocal", Role::Stabs, { {"osc1Wave",0},{"oscMix",0},{"formant",0.85f},{"vowel",0.75f},{"cutoff",3500},{"envAmt",0},{"aD",0.25f},{"aS",0},{"aR",0.12f},{"delayMix",0.2f},{"reverbMix",0.25f},{"subLevel",0} } },
        { "Chop Vox", "Vocal", Role::Pluck, { {"osc1Wave",2},{"osc2Wave",0},{"formant",0.8f},{"vowel",0.25f},{"lfoTarget",4},{"lfoRate",1},{"lfoShape",4},{"lfoDepth",0.6f},{"cutoff",5000},{"envAmt",0},{"aD",0.15f},{"aS",0},{"subLevel",0} } },
        { "Vox Ee Lead", "Vocal", Role::Lead, { {"osc1Wave",0},{"osc2Wave",2},{"formant",0.75f},{"vowel",0.5f},{"cutoff",5000},{"envAmt",0},{"polyMode",2},{"glide",0.05f},{"aS",0.8f},{"delayMix",0.2f},{"reverbMix",0.2f},{"subLevel",0} } },

        // ---------------- Leads ----------------
        { "Dark Lead", "Leads", Role::Lead, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",10},{"cutoff",1200},{"reso",0.3f},{"envAmt",0.35f},{"polyMode",2},{"glide",0.05f},{"aS",0.8f},{"delayMix",0.25f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "Acid Lead", "Leads", Role::Lead, { {"osc1Wave",0},{"oscMix",0},{"cutoff",600},{"reso",0.75f},{"envAmt",0.6f},{"fD",0.18f},{"fS",0},{"polyMode",2},{"glide",0.06f},{"drive",0.4f},{"accent",0.9f},{"delayMix",0.2f},{"subLevel",0} } },
        { "Hypnotic Lead", "Leads", Role::Lead, { {"osc1Wave",1},{"osc2Wave",2},{"cutoff",900},{"reso",0.4f},{"lfoTarget",0},{"lfoRate",6},{"lfoDepth",0.35f},{"delayMix",0.3f},{"delayFb",0.5f},{"polyMode",1},{"subLevel",0} } },
        { "Sine Whistle", "Leads", Role::Lead, { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.15f},{"cutoff",8000},{"envAmt",0},{"polyMode",2},{"glide",0.1f},{"lfoTarget",1},{"lfoRate",1},{"lfoDepth",0.12f},{"reverbMix",0.3f},{"subLevel",0} } },

        // ---------------- Pads ----------------
        { "Dark Pad", "Pads", Role::Pad, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",12},{"unison",5},{"uniDetune",0.3f},{"cutoff",700},{"reso",0.15f},{"envAmt",0.1f},{"aA",0.8f},{"aD",1},{"aS",0.8f},{"aR",1.5f},{"reverbMix",0.45f},{"chorus",0.3f},{"subLevel",0} } },
        { "Atmos", "Pads", Role::Pad, { {"osc1Wave",3},{"osc2Wave",0},{"unison",5},{"cutoff",1200},{"lfoTarget",0},{"lfoRate",11},{"lfoDepth",0.3f},{"aA",1.5f},{"aS",0.9f},{"aR",2.5f},{"reverbMix",0.6f},{"reverbSize",0.9f},{"subLevel",0} } },
        { "Strings Night", "Pads", Role::Pad, { {"osc1Wave",0},{"oscMix",0},{"unison",7},{"uniDetune",0.25f},{"cutoff",2200},{"envAmt",0},{"aA",0.4f},{"aR",1.0f},{"aS",0.9f},{"chorus",0.25f},{"reverbMix",0.4f},{"subLevel",0} } },
        { "Short Pad", "Pads", Role::Pad, { {"osc1Wave",0},{"osc2Wave",1},{"unison",3},{"cutoff",1000},{"envAmt",0.3f},{"aA",0.02f},{"aD",0.8f},{"aS",0.2f},{"aR",0.4f},{"pump",0.6f},{"reverbMix",0.3f},{"subLevel",0} } },

        // ---------------- Arps ----------------
        { "Rolling Seq", "Arps", Role::Arp, { {"osc1Wave",0},{"osc2Wave",1},{"cutoff",700},{"reso",0.45f},{"envAmt",0.6f},{"fD",0.1f},{"fS",0},{"aD",0.15f},{"aS",0},{"delayMix",0.25f},{"delayTime",3},{"lfoTarget",0},{"lfoRate",11},{"lfoDepth",0.25f},{"subLevel",0} } },
        { "Techno Sequence", "Arps", Role::Arp, { {"osc1Wave",2},{"pulseWidth",0.3f},{"oscMix",0},{"cutoff",500},{"reso",0.55f},{"envAmt",0.7f},{"fD",0.09f},{"fS",0},{"aD",0.12f},{"aS",0},{"drive",0.3f},{"delayMix",0.15f},{"subLevel",0} } },
        { "Bell Arp", "Arps", Role::Arp, { {"osc1Wave",3},{"osc2Wave",4},{"osc2Semi",24},{"oscMix",0.3f},{"cutoff",6000},{"envAmt",0},{"aD",0.3f},{"aS",0},{"delayMix",0.3f},{"reverbMix",0.3f},{"subLevel",0} } },

        // ---------------- FX ----------------
        { "Noise Riser", "FX", Role::FX, { {"oscMix",0},{"osc1Wave",4},{"noiseLevel",1},{"subLevel",0},{"filterType",2},{"cutoff",300},{"reso",0.4f},{"envAmt",1},{"fA",5},{"fS",1},{"aA",3},{"aS",1},{"aR",2},{"reverbMix",0.5f} } },
        { "Impact Drop", "FX", Role::FX, { {"osc1Wave",4},{"oscMix",0},{"noiseLevel",0.4f},{"subLevel",0.6f},{"cutoff",2000},{"envAmt",-0.6f},{"fD",1.5f},{"aD",2},{"aS",0},{"aR",1.5f},{"reverbMix",0.6f} } },
        { "Space Sweep", "FX", Role::FX, { {"osc1Wave",0},{"oscMix",0},{"unison",7},{"filterType",2},{"cutoff",300},{"fA",4},{"fS",1},{"envAmt",0.9f},{"aA",1},{"aS",1},{"aR",2},{"reverbMix",0.7f},{"delayMix",0.4f},{"subLevel",0} } },

        // ---------------- v2: new engines ----------------
        { "Ladder Sub Groove", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",-12},{"oscMix",0.3f},{"subLevel",0.45f},{"filterType",4},{"cutoff",280},{"reso",0.45f},{"envAmt",0.55f},{"fD",0.17f},{"fS",0},{"aD",0.25f},{"aS",0.45f},{"aR",0.06f},{"drive",0.3f},{"polyMode",1},{"m1Src",3},{"m1Dst",0},{"m1Amt",0.35f},{"delayMix",0},{"reverbMix",0} } },
        { "303 Night", "Bass", Role::Bass, { {"osc1Wave",0},{"oscMix",0},{"subLevel",0.15f},{"filterType",5},{"cutoff",330},{"reso",0.82f},{"envAmt",0.7f},{"fD",0.18f},{"fS",0},{"accent",0.9f},{"polyMode",2},{"glide",0.06f},{"drive",0.4f},{"m1Src",3},{"m1Dst",0},{"m1Amt",0.3f},{"delayMix",0.1f},{"delayMode",1},{"reverbMix",0.03f} } },
        { "Fold Bass", "Bass", Role::Bass, { {"osc1Wave",10},{"shape",0.35f},{"osc2Wave",4},{"osc2Semi",-12},{"oscMix",0.35f},{"subLevel",0.4f},{"cutoff",900},{"reso",0.2f},{"envAmt",0.35f},{"fD",0.15f},{"aD",0.2f},{"aS",0.5f},{"aR",0.05f},{"lfo2Rate",9},{"lfo2Target",5},{"lfo2Depth",0.3f},{"polyMode",1},{"delayMix",0},{"reverbMix",0} } },
        { "FM Bass Knock", "Bass", Role::Bass, { {"osc1Wave",8},{"fmRatio",1},{"shape",0.45f},{"oscMix",0},{"subLevel",0.45f},{"cutoff",1400},{"envAmt",0.3f},{"fD",0.1f},{"aD",0.18f},{"aS",0.2f},{"aR",0.05f},{"pEnvAmt",5},{"pEnvDecay",0.03f},{"polyMode",1},{"delayMix",0},{"reverbMix",0} } },
        { "Sync Growl Bass", "Bass", Role::Bass, { {"osc1Wave",9},{"shape",0.4f},{"osc2Wave",0},{"osc2Semi",-12},{"oscMix",0.3f},{"subLevel",0.4f},{"cutoff",700},{"reso",0.3f},{"envAmt",0.4f},{"fD",0.2f},{"lfoTarget",5},{"lfoRate",5},{"lfoDepth",0.35f},{"drive",0.35f},{"polyMode",1},{"delayMix",0},{"reverbMix",0} } },
        { "Vintage Moog Bass", "Bass", Role::Bass, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",6},{"oscMix",0.5f},{"subLevel",0.35f},{"filterType",6},{"cutoff",450},{"reso",0.3f},{"envAmt",0.5f},{"fD",0.22f},{"fS",0.1f},{"aD",0.3f},{"aS",0.6f},{"aR",0.07f},{"drift",0.35f},{"polyMode",1},{"glide",0.02f},{"delayMix",0},{"reverbMix",0.03f} } },

        { "Supersaw Rave Stab", "Stabs", Role::Stabs, { {"osc1Wave",7},{"uniDetune",0.45f},{"oscMix",0},{"cutoff",2600},{"reso",0.15f},{"envAmt",0.4f},{"fD",0.15f},{"fS",0},{"aD",0.28f},{"aS",0},{"aR",0.15f},{"reverbMix",0.3f},{"delayMix",0.2f},{"pump",0.4f},{"subLevel",0},{"width",1.4f} } },
        { "Brass Stab", "Stabs", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",9},{"filterType",6},{"cutoff",700},{"reso",0.1f},{"envAmt",0.6f},{"fA",0.03f},{"fD",0.25f},{"fS",0.2f},{"aA",0.01f},{"aD",0.3f},{"aS",0.3f},{"aR",0.12f},{"pEnvAmt",-1.5f},{"pEnvDecay",0.05f},{"drift",0.3f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "Gated Chord Stab", "Stabs", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Detune",10},{"unison",3},{"cutoff",1500},{"envAmt",0.25f},{"aD",0.6f},{"aS",0.6f},{"aR",0.2f},{"gate",1},{"gatePattern",1},{"reverbMix",0.25f},{"delayMix",0.15f},{"subLevel",0} } },
        { "Vintage Chord Mem", "Chords", Role::Chords, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.4f},{"filterType",6},{"cutoff",1300},{"reso",0.2f},{"envAmt",0.4f},{"fD",0.35f},{"aD",0.7f},{"aS",0.35f},{"aR",0.3f},{"chorus",0.45f},{"chorusMode",1},{"drift",0.4f},{"reverbMix",0.25f},{"subLevel",0} } },
        { "Trance Gate Chords", "Chords", Role::Chords, { {"osc1Wave",7},{"uniDetune",0.35f},{"oscMix",0},{"cutoff",1800},{"envAmt",0.1f},{"aA",0.01f},{"aS",0.9f},{"aR",0.2f},{"gate",1},{"gatePattern",2},{"reverbMix",0.3f},{"delayMix",0.2f},{"subLevel",0} } },

        { "FM Bell", "Plucks", Role::Pluck, { {"osc1Wave",8},{"fmRatio",4},{"shape",0.5f},{"osc2Wave",4},{"osc2Semi",12},{"oscMix",0.15f},{"cutoff",7000},{"envAmt",0},{"aD",0.6f},{"aS",0},{"aR",0.4f},{"m1Src",2},{"m1Dst",5},{"m1Amt",0.5f},{"reverbMix",0.35f},{"delayMix",0.25f},{"delayMode",1},{"subLevel",0} } },
        { "Kalimba", "Plucks", Role::Pluck, { {"osc1Wave",8},{"fmRatio",3},{"shape",0.25f},{"oscMix",0},{"cutoff",5000},{"envAmt",0},{"aD",0.3f},{"aS",0},{"aR",0.2f},{"pEnvAmt",2},{"pEnvDecay",0.015f},{"reverbMix",0.25f},{"subLevel",0} } },
        { "Steel Drum", "Plucks", Role::Pluck, { {"osc1Wave",8},{"fmRatio",2},{"shape",0.35f},{"osc2Wave",4},{"osc2Semi",19},{"oscMix",0.2f},{"filterType",1},{"cutoff",3500},{"envAmt",0.2f},{"aD",0.4f},{"aS",0},{"aR",0.2f},{"chorus",0.2f},{"reverbMix",0.25f},{"delayMix",0.15f},{"subLevel",0} } },
        { "Sync Pluck", "Plucks", Role::Pluck, { {"osc1Wave",9},{"shape",0.5f},{"oscMix",0},{"cutoff",1800},{"reso",0.25f},{"envAmt",0.5f},{"fD",0.12f},{"fS",0},{"aD",0.22f},{"aS",0},{"m1Src",2},{"m1Dst",5},{"m1Amt",0.6f},{"delayMix",0.25f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "Vox Chop Pluck", "Vocal", Role::Pluck, { {"osc1Wave",0},{"osc2Wave",2},{"formant",0.9f},{"vowel",0.15f},{"lfo2Target",4},{"lfo2Rate",1},{"lfo2Shape",4},{"lfo2Depth",0.7f},{"cutoff",4500},{"envAmt",0},{"aD",0.12f},{"aS",0},{"aR",0.06f},{"pEnvAmt",-2},{"pEnvDecay",0.04f},{"delayMix",0.2f},{"reverbMix",0.2f},{"subLevel",0} } },

        { "Sync Lead", "Leads", Role::Lead, { {"osc1Wave",9},{"shape",0.3f},{"osc2Wave",0},{"osc2Detune",8},{"cutoff",2200},{"reso",0.2f},{"envAmt",0.3f},{"lfoTarget",5},{"lfoRate",9},{"lfoDepth",0.4f},{"polyMode",2},{"glide",0.05f},{"aS",0.8f},{"delayMix",0.25f},{"reverbMix",0.2f},{"subLevel",0} } },
        { "Flute Night", "Leads", Role::Lead, { {"osc1Wave",4},{"osc2Wave",3},{"oscMix",0.2f},{"noiseLevel",0.08f},{"filterType",1},{"cutoff",3500},{"envAmt",0},{"aA",0.04f},{"aS",0.85f},{"aR",0.2f},{"lfoTarget",1},{"lfoRate",6},{"lfoDepth",0.06f},{"polyMode",2},{"glide",0.06f},{"reverbMix",0.35f},{"delayMix",0.2f},{"subLevel",0} } },
        { "Brass Lead", "Leads", Role::Lead, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",10},{"filterType",6},{"cutoff",900},{"reso",0.1f},{"envAmt",0.55f},{"fA",0.05f},{"fD",0.4f},{"fS",0.35f},{"aA",0.02f},{"aS",0.85f},{"pEnvAmt",-1},{"pEnvDecay",0.06f},{"polyMode",2},{"glide",0.04f},{"drift",0.3f},{"reverbMix",0.25f},{"subLevel",0} } },
        { "Supersaw Lead", "Leads", Role::Lead, { {"osc1Wave",7},{"uniDetune",0.4f},{"oscMix",0},{"cutoff",3000},{"envAmt",0.2f},{"polyMode",2},{"glide",0.03f},{"aS",0.85f},{"delayMix",0.3f},{"delayMode",1},{"reverbMix",0.3f},{"subLevel",0},{"width",1.4f} } },

        { "Vintage Pad", "Pads", Role::Pad, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.35f},{"filterType",6},{"cutoff",900},{"reso",0.15f},{"aA",0.9f},{"aS",0.85f},{"aR",1.6f},{"chorus",0.6f},{"chorusMode",1},{"drift",0.5f},{"lfo2Target",0},{"lfo2Rate",12},{"lfo2Depth",0.25f},{"reverbMix",0.45f},{"subLevel",0} } },
        { "FM Glass Pad", "Pads", Role::Pad, { {"osc1Wave",8},{"fmRatio",2},{"shape",0.2f},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.3f},{"cutoff",4000},{"envAmt",0},{"aA",1.2f},{"aS",0.8f},{"aR",2},{"lfoTarget",5},{"lfoRate",11},{"lfoDepth",0.3f},{"reverbMix",0.55f},{"subLevel",0} } },

        { "Acid Arp", "Arps", Role::Arp, { {"osc1Wave",0},{"oscMix",0},{"filterType",5},{"cutoff",500},{"reso",0.75f},{"envAmt",0.6f},{"fD",0.12f},{"fS",0},{"aD",0.15f},{"aS",0},{"accent",0.8f},{"lfo2Target",0},{"lfo2Rate",12},{"lfo2Depth",0.3f},{"delayMix",0.25f},{"delayMode",1},{"subLevel",0} } },
        { "FM Bell Arp", "Arps", Role::Arp, { {"osc1Wave",8},{"fmRatio",5},{"shape",0.35f},{"oscMix",0},{"cutoff",6000},{"envAmt",0},{"aD",0.25f},{"aS",0},{"delayMix",0.3f},{"reverbMix",0.3f},{"subLevel",0} } },

        // ---------------- Percussion (melodic perc that plays its own groove) ----------------
        { "Bongo", "Percussion", Role::Perc, { {"osc1Wave",4},{"oscMix",0},{"subLevel",0},{"noiseLevel",0.05f},{"cutoff",3000},{"envAmt",0},{"aD",0.12f},{"aS",0},{"aR",0.05f},{"pEnvAmt",7},{"pEnvDecay",0.02f},{"reverbMix",0.12f},{"delayMix",0} } },
        { "Conga", "Percussion", Role::Perc, { {"osc1Wave",4},{"osc2Wave",3},{"oscMix",0.15f},{"subLevel",0},{"noiseLevel",0.04f},{"cutoff",2200},{"envAmt",0},{"aD",0.2f},{"aS",0},{"aR",0.06f},{"pEnvAmt",5},{"pEnvDecay",0.03f},{"reverbMix",0.12f},{"delayMix",0} } },
        { "Rimshot", "Percussion", Role::Perc, { {"osc1Wave",3},{"osc2Wave",1},{"osc2Semi",7},{"oscMix",0.4f},{"subLevel",0},{"noiseLevel",0.3f},{"filterType",2},{"cutoff",1800},{"reso",0.4f},{"envAmt",0},{"aD",0.05f},{"aS",0},{"aR",0.03f},{"pEnvAmt",12},{"pEnvDecay",0.008f},{"reverbMix",0.15f},{"delayMix",0} } },
        { "Clave", "Percussion", Role::Perc, { {"osc1Wave",4},{"osc2Wave",4},{"osc2Semi",24},{"oscMix",1},{"subLevel",0},{"filterType",2},{"cutoff",2500},{"reso",0.5f},{"envAmt",0},{"aD",0.06f},{"aS",0},{"aR",0.03f},{"reverbMix",0.15f},{"delayMix",0.1f} } },
        { "Cowbell", "Percussion", Role::Perc, { {"osc1Wave",1},{"osc2Wave",1},{"osc2Semi",7},{"oscMix",0.5f},{"subLevel",0},{"filterType",2},{"cutoff",900},{"reso",0.45f},{"envAmt",0},{"aD",0.15f},{"aS",0},{"aR",0.05f},{"reverbMix",0.1f},{"delayMix",0} } },
        { "Wood Block", "Percussion", Role::Perc, { {"osc1Wave",3},{"oscMix",0},{"subLevel",0},{"filterType",2},{"cutoff",1500},{"reso",0.6f},{"envAmt",0},{"aD",0.07f},{"aS",0},{"aR",0.03f},{"pEnvAmt",3},{"pEnvDecay",0.01f},{"reverbMix",0.12f},{"delayMix",0} } },
        { "Tom Low", "Percussion", Role::Perc, { {"osc1Wave",4},{"oscMix",0},{"subLevel",0.2f},{"noiseLevel",0.03f},{"cutoff",1500},{"envAmt",0},{"aD",0.3f},{"aS",0},{"aR",0.1f},{"pEnvAmt",12},{"pEnvDecay",0.05f},{"reverbMix",0.15f},{"delayMix",0} } },
        { "Shaker Tick", "Percussion", Role::Perc, { {"osc1Wave",4},{"oscMix",0},{"subLevel",0},{"noiseLevel",1},{"filterType",3},{"cutoff",5000},{"reso",0.2f},{"envAmt",0},{"aD",0.09f},{"aS",0},{"aR",0.03f},{"velSens",0.9f},{"reverbMix",0.1f},{"delayMix",0} } },
        { "Metal Tick", "Percussion", Role::Perc, { {"osc1Wave",8},{"fmRatio",7},{"shape",0.7f},{"oscMix",0},{"subLevel",0},{"filterType",3},{"cutoff",2500},{"envAmt",0},{"aD",0.06f},{"aS",0},{"aR",0.04f},{"reverbMix",0.12f},{"delayMix",0.15f} } },
        { "FM Perc Pluck", "Percussion", Role::Perc, { {"osc1Wave",8},{"fmRatio",3},{"shape",0.5f},{"oscMix",0},{"subLevel",0},{"cutoff",4000},{"envAmt",0},{"aD",0.1f},{"aS",0},{"aR",0.05f},{"pEnvAmt",4},{"pEnvDecay",0.01f},{"m1Src",2},{"m1Dst",5},{"m1Amt",0.6f},{"reverbMix",0.15f},{"delayMix",0.15f} } },

        // ---------------- Funk & Disco (instrument-specific patterns) ----------------
        { "Rhodes Classic", "Keys & Funk", Role::Chords, { {"osc1Wave",8},{"fmRatio",1},{"shape",0.3f},{"osc2Wave",4},{"osc2Semi",24},{"oscMix",0.12f},{"filterType",1},{"cutoff",3200},{"envAmt",0.15f},{"aD",1.6f},{"aS",0.15f},{"aR",0.35f},{"keyTrack",0.6f},{"m1Src",3},{"m1Dst",5},{"m1Amt",0.45f},{"lfoTarget",2},{"lfoRate",4},{"lfoDepth",0.12f},{"chorus",0.35f},{"chorusMode",1},{"reverbMix",0.2f},{"subLevel",0} }, StyleRhodes },
        { "Rhodes Bark", "Keys & Funk", Role::Chords, { {"osc1Wave",8},{"fmRatio",1},{"shape",0.55f},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.15f},{"filterType",1},{"cutoff",2600},{"envAmt",0.25f},{"fD",0.3f},{"aD",1.2f},{"aS",0.2f},{"aR",0.3f},{"drive",0.35f},{"m1Src",3},{"m1Dst",5},{"m1Amt",0.6f},{"lfoTarget",3},{"lfoRate",3},{"lfoDepth",0.35f},{"reverbMix",0.18f},{"subLevel",0} }, StyleRhodes },
        { "Hammond Rotor", "Keys & Funk", Role::Stabs, { {"osc1Wave",5},{"osc2Wave",5},{"osc2Semi",12},{"oscMix",0.35f},{"filterType",1},{"cutoff",4500},{"reso",0},{"envAmt",0.05f},{"aA",0.004f},{"aD",0.4f},{"aS",0.75f},{"aR",0.08f},{"lfoTarget",3},{"lfoRate",1},{"lfoDepth",0.45f},{"lfo2Target",1},{"lfo2Rate",1},{"lfo2Depth",0.04f},{"chorus",0.3f},{"chorusMode",1},{"drive",0.3f},{"sat",0.25f},{"reverbMix",0.15f},{"subLevel",0} }, StyleOrgan },
        { "Clav Funk", "Keys & Funk", Role::Stabs, { {"osc1Wave",2},{"pulseWidth",0.15f},{"osc2Wave",2},{"osc2Semi",12},{"oscMix",0.25f},{"filterType",1},{"cutoff",900},{"reso",0.3f},{"envAmt",0.65f},{"fD",0.09f},{"fS",0},{"aD",0.2f},{"aS",0},{"aR",0.05f},{"keyTrack",0.5f},{"m1Src",3},{"m1Dst",0},{"m1Amt",0.4f},{"reverbMix",0.1f},{"delayMix",0.1f},{"subLevel",0} }, StyleClav },
        { "Funk Guitar Mute", "Keys & Funk", Role::Stabs, { {"osc1Wave",2},{"pulseWidth",0.22f},{"osc2Wave",0},{"osc2Detune",6},{"oscMix",0.3f},{"noiseLevel",0.06f},{"filterType",2},{"cutoff",1400},{"reso",0.35f},{"envAmt",0.35f},{"fD",0.05f},{"fS",0},{"aD",0.07f},{"aS",0},{"aR",0.03f},{"velSens",0.8f},{"reverbMix",0.12f},{"delayMix",0.08f},{"subLevel",0} }, StyleGuitar },
        { "Funk Guitar Wah", "Keys & Funk", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.3f},{"oscMix",0.35f},{"noiseLevel",0.04f},{"filterType",2},{"cutoff",900},{"reso",0.6f},{"envAmt",0.2f},{"aD",0.12f},{"aS",0},{"aR",0.04f},{"lfoTarget",0},{"lfoRate",6},{"lfoShape",1},{"lfoDepth",0.55f},{"m1Src",3},{"m1Dst",0},{"m1Amt",0.35f},{"reverbMix",0.12f},{"delayMix",0.12f},{"subLevel",0} }, StyleGuitar },
        { "Offbeat Guitar Chop", "Keys & Funk", Role::Stabs, { {"osc1Wave",2},{"pulseWidth",0.3f},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.25f},{"filterType",1},{"cutoff",2200},{"reso",0.2f},{"envAmt",0.3f},{"fD",0.06f},{"aD",0.1f},{"aS",0},{"aR",0.04f},{"delayMix",0.22f},{"delayTime",5},{"reverbMix",0.18f},{"subLevel",0} }, StyleGuitar },
        { "Disco Strings", "Keys & Funk", Role::Stabs, { {"osc1Wave",7},{"uniDetune",0.3f},{"oscMix",0},{"filterType",1},{"cutoff",3800},{"envAmt",0.15f},{"aA",0.01f},{"aD",0.35f},{"aS",0.35f},{"aR",0.22f},{"chorus",0.4f},{"chorusMode",1},{"reverbMix",0.3f},{"pump",0.3f},{"subLevel",0},{"width",1.4f} }, StyleDisco },
        { "Sax Stab", "Keys & Funk", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.35f},{"oscMix",0.4f},{"noiseLevel",0.05f},{"formant",0.4f},{"vowel",0.65f},{"filterType",6},{"cutoff",1200},{"reso",0.15f},{"envAmt",0.5f},{"fA",0.02f},{"fD",0.2f},{"fS",0.3f},{"aA",0.01f},{"aD",0.25f},{"aS",0.3f},{"aR",0.1f},{"pEnvAmt",-1.5f},{"pEnvDecay",0.06f},{"drift",0.35f},{"reverbMix",0.2f},{"subLevel",0} }, StyleHorns },
        { "Trumpet Stab", "Keys & Funk", Role::Stabs, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",5},{"oscMix",0.45f},{"filterType",6},{"cutoff",1600},{"reso",0.1f},{"envAmt",0.55f},{"fA",0.025f},{"fD",0.15f},{"fS",0.35f},{"aA",0.008f},{"aD",0.2f},{"aS",0.35f},{"aR",0.08f},{"pEnvAmt",-2},{"pEnvDecay",0.04f},{"drift",0.25f},{"reverbMix",0.2f},{"delayMix",0.1f},{"subLevel",0} }, StyleHorns },
        { "Juno Chords", "Keys & Funk", Role::Chords, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.4f},{"oscMix",0.5f},{"subLevel",0.1f},{"filterType",1},{"cutoff",1500},{"reso",0.15f},{"envAmt",0.2f},{"aA",0.01f},{"aD",0.8f},{"aS",0.7f},{"aR",0.35f},{"lfo2Target",5},{"lfo2Rate",9},{"lfo2Depth",0.3f},{"chorus",0.6f},{"chorusMode",1},{"drift",0.3f},{"reverbMix",0.25f} }, StyleJuno },
        { "Juno Hollow", "Keys & Funk", Role::Chords, { {"osc1Wave",2},{"pulseWidth",0.25f},{"osc2Wave",1},{"osc2Semi",12},{"oscMix",0.3f},{"subLevel",0},{"filterType",1},{"cutoff",1100},{"reso",0.25f},{"envAmt",0.3f},{"fD",0.5f},{"aA",0.005f},{"aD",0.6f},{"aS",0.5f},{"aR",0.3f},{"chorus",0.7f},{"chorusMode",1},{"reverbMix",0.3f},{"width",1.3f} }, StyleJuno },
        { "Donk Bounce", "Bass", Role::Bass, { {"osc1Wave",1},{"osc2Wave",4},{"osc2Semi",12},{"oscMix",0.35f},{"subLevel",0.3f},{"filterType",2},{"cutoff",700},{"reso",0.55f},{"envAmt",0.45f},{"fD",0.07f},{"fS",0},{"aD",0.13f},{"aS",0},{"aR",0.04f},{"pEnvAmt",7},{"pEnvDecay",0.02f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.04f} }, StyleDonk },
        { "Donk Pipe", "Bass", Role::Bass, { {"osc1Wave",8},{"fmRatio",2},{"shape",0.4f},{"oscMix",0},{"subLevel",0.35f},{"cutoff",1600},{"envAmt",0.3f},{"fD",0.08f},{"aD",0.15f},{"aS",0},{"aR",0.04f},{"pEnvAmt",12},{"pEnvDecay",0.015f},{"polyMode",1},{"delayMix",0},{"reverbMix",0.04f} }, StyleDonk },
        { "Talkbox Hook", "Vocal", Role::Lead, { {"osc1Wave",0},{"osc2Wave",2},{"pulseWidth",0.3f},{"oscMix",0.4f},{"formant",1},{"vowel",0.2f},{"m1Src",2},{"m1Dst",4},{"m1Amt",0.6f},{"filterType",1},{"cutoff",3500},{"envAmt",0.2f},{"fA",0.04f},{"fD",0.25f},{"fS",0.3f},{"polyMode",2},{"glide",0.07f},{"aS",0.85f},{"aR",0.1f},{"delayMix",0.15f},{"reverbMix",0.2f},{"subLevel",0} }, StyleTalk },
        { "Vocoder Hook", "Vocal", Role::Lead, { {"osc1Wave",7},{"uniDetune",0.2f},{"oscMix",0},{"noiseLevel",0.05f},{"formant",0.85f},{"vowel",0.35f},{"lfo2Target",4},{"lfo2Rate",3},{"lfo2Shape",4},{"lfo2Depth",0.4f},{"cutoff",4000},{"envAmt",0},{"polyMode",2},{"glide",0.04f},{"aS",0.85f},{"chorus",0.3f},{"delayMix",0.2f},{"reverbMix",0.25f},{"subLevel",0} }, StyleTalk },
        { "Whistle", "Leads", Role::Lead, { {"osc1Wave",4},{"oscMix",0},{"noiseLevel",0.03f},{"filterType",1},{"cutoff",7000},{"reso",0},{"envAmt",0},{"keyTrack",0},{"aA",0.03f},{"aS",0.9f},{"aR",0.12f},{"lfoTarget",1},{"lfoRate",4},{"lfoDepth",0.08f},{"pEnvAmt",-3},{"pEnvDecay",0.06f},{"polyMode",2},{"glide",0.12f},{"reverbMix",0.35f},{"delayMix",0.25f},{"subLevel",0} }, StyleWhistle },
        { "Cowbell 808", "Percussion", Role::Perc, { {"osc1Wave",1},{"osc2Wave",1},{"osc2Semi",7},{"osc2Detune",0},{"oscMix",0.5f},{"subLevel",0},{"filterType",2},{"cutoff",1100},{"reso",0.5f},{"envAmt",0},{"aD",0.18f},{"aS",0},{"aR",0.06f},{"reverbMix",0.1f},{"delayMix",0.08f} }, StyleCowbell },

        // ---------------- Help-Vibe (main reference) ----------------
        { "Help Bass", "Help-Vibe", Role::Bass, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",-12},{"oscMix",0.35f},{"subLevel",0.5f},{"cutoff",320},{"reso",0.4f},{"envAmt",0.55f},{"fD",0.16f},{"fS",0.05f},{"aD",0.22f},{"aS",0.4f},{"aR",0.06f},{"drive",0.3f},{"sat",0.2f},{"polyMode",1},{"glide",0.03f},{"pump",0.25f},{"delayMix",0},{"reverbMix",0} } },
        { "Help Stab", "Help-Vibe", Role::Stabs, { {"osc1Wave",5},{"osc2Wave",0},{"oscMix",0.35f},{"cutoff",1400},{"envAmt",0.45f},{"fD",0.12f},{"fS",0},{"aD",0.18f},{"aS",0},{"aR",0.12f},{"reverbMix",0.25f},{"delayMix",0.25f},{"pump",0.35f},{"subLevel",0} } },
        { "Help Pluck", "Help-Vibe", Role::Pluck, { {"osc1Wave",2},{"pulseWidth",0.3f},{"osc2Wave",0},{"osc2Semi",12},{"oscMix",0.25f},{"cutoff",700},{"reso",0.4f},{"envAmt",0.65f},{"fD",0.13f},{"fS",0},{"aD",0.25f},{"aS",0},{"delayMix",0.3f},{"delayTime",5},{"reverbMix",0.25f},{"subLevel",0} } },
        { "Help Lead", "Help-Vibe", Role::Lead, { {"osc1Wave",0},{"osc2Wave",1},{"unison",3},{"cutoff",1100},{"reso",0.3f},{"envAmt",0.4f},{"polyMode",2},{"glide",0.04f},{"delayMix",0.25f},{"reverbMix",0.2f},{"sat",0.2f},{"subLevel",0} } },
    };
}

// =============================================================================
// Curated "Tech House" sounds: finished sounds modelled on the reference tracks
// (TOBEHONEST, Franky Rizardo, Cloonee, Prospa, PAWSA). Dark cutoff, almost mono,
// sidechain on, and each one only plays the riff families that suit it.
struct Cur { const char* name; const char* cat; Role role; const char* base; V v; const char* fam; const char* info; int style = 0; };

const V& archetypeValues (const char* name)
{
    static std::map<juce::String, V> m = []
    {
        std::map<juce::String, V> out;
        for (auto& a : archetypes()) out[a.name] = a.v;
        return out;
    }();
    static const V none;
    auto it = m.find (name);
    return it != m.end() ? it->second : none;
}

std::vector<Cur> curatedList()
{
    const V bassFx { {"delayMix",0},{"reverbMix",0},{"chorus",0} };
    return {
        // ---------------- Bass ----------------
        { "Careless Roller", "Bass", Role::Bass, nullptr, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",-12},{"oscMix",0.3f},{"subLevel",0.45f},{"filterType",4},{"cutoff",360},{"reso",0.35f},{"envAmt",0.5f},{"fD",0.13f},{"fS",0.05f},{"aD",0.18f},{"aS",0.35f},{"aR",0.05f},{"drive",0.3f},{"sat",0.25f},{"polyMode",1},{"glide",0.02f},{"pump",0.15f},{"width",0.2f},{"drift",0.2f} },
          "r", "Rollender Mittenbass, wie Too Cool To Be Careless" },
        { "Careless Sub", "Bass", Role::Bass, nullptr, { {"osc1Wave",4},{"osc2Wave",3},{"oscMix",0.25f},{"subLevel",0.3f},{"cutoff",700},{"reso",0.1f},{"envAmt",0.2f},{"fD",0.1f},{"aD",0.2f},{"aS",0.5f},{"aR",0.05f},{"sat",0.3f},{"polyMode",1},{"pump",0.15f},{"width",0} },
          "rz", "Runder Sub für dichte Drums" },
        { "Good Girl Rubber", "Bass", Role::Bass, nullptr, { {"osc1Wave",2},{"pulseWidth",0.35f},{"osc2Wave",0},{"osc2Semi",-12},{"oscMix",0.35f},{"subLevel",0.4f},{"cutoff",450},{"reso",0.45f},{"envAmt",0.55f},{"fD",0.12f},{"fS",0},{"aD",0.2f},{"aS",0.3f},{"aR",0.05f},{"pEnvAmt",2},{"pEnvDecay",0.08f},{"drive",0.35f},{"polyMode",1},{"glide",0.04f},{"pump",0.2f},{"width",0.2f} },
          "f", "Gummi-Bass, wie Good Girl" },
        { "Talking Drop", "Bass", Role::Bass, nullptr, { {"osc1Wave",0},{"osc2Wave",1},{"osc2Semi",-12},{"formant",0.5f},{"vowel",0.35f},{"cutoff",1200},{"reso",0.2f},{"envAmt",0.3f},{"fD",0.15f},{"aD",0.22f},{"aS",0.3f},{"aR",0.05f},{"pEnvAmt",3},{"pEnvDecay",0.06f},{"subLevel",0.45f},{"polyMode",1},{"sat",0.25f},{"width",0.2f} },
          "fr", "Sprechender Bass mit kurzem Pitch-Fall" },
        { "Walking Organ Bass", "Bass", Role::Bass, nullptr, { {"osc1Wave",5},{"osc2Wave",4},{"oscMix",0.35f},{"subLevel",0.3f},{"filterType",1},{"cutoff",1300},{"reso",0.1f},{"envAmt",0.25f},{"fD",0.15f},{"aD",0.25f},{"aS",0.55f},{"aR",0.06f},{"sat",0.2f},{"polyMode",1},{"width",0.2f} },
          "w", "Orgel-Bass, wie Dont You Want My Love" },
        { "Walking Analog", "Bass", Role::Bass, nullptr, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",6},{"oscMix",0.5f},{"subLevel",0.35f},{"filterType",6},{"cutoff",520},{"reso",0.3f},{"envAmt",0.45f},{"fD",0.2f},{"fS",0.1f},{"aD",0.3f},{"aS",0.55f},{"aR",0.07f},{"drift",0.35f},{"polyMode",1},{"glide",0.02f},{"width",0.2f} },
          "w", "Warmer Analog-Bass" },
        { "Worldwide Sub", "Bass", Role::Bass, nullptr, { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.12f},{"subLevel",0.3f},{"cutoff",900},{"envAmt",0},{"aA",0.003f},{"aD",0.5f},{"aS",0.9f},{"aR",0.08f},{"sat",0.3f},{"polyMode",2},{"glide",0.05f},{"pump",0.25f},{"width",0} },
          "s", "Gehaltener Sub, wie Worldwide" },
        { "Worldwide Growl", "Bass", Role::Bass, nullptr, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",18},{"oscMix",0.5f},{"subLevel",0.45f},{"filterType",4},{"cutoff",300},{"reso",0.3f},{"envAmt",0.2f},{"fD",0.4f},{"aS",0.85f},{"aR",0.1f},{"drive",0.35f},{"sat",0.2f},{"polyMode",2},{"glide",0.05f},{"lfoTarget",0},{"lfoRate",6},{"lfoDepth",0.12f},{"pump",0.25f},{"width",0.3f} },
          "s", "Langer, knurrender Bass" },
        { "Free Mind Crawl", "Bass", Role::Bass, nullptr, { {"osc1Wave",4},{"osc2Wave",0},{"oscMix",0.2f},{"subLevel",0.4f},{"cutoff",260},{"reso",0.25f},{"envAmt",0.35f},{"fD",0.1f},{"aD",0.18f},{"aS",0.55f},{"aR",0.05f},{"sat",0.35f},{"drive",0.2f},{"polyMode",1},{"pump",0.2f},{"width",0} },
          "c", "Sehr tiefer Sub, wie Free Your Mind" },
        { "Phrygian Grit", "Bass", Role::Bass, nullptr, { {"osc1Wave",10},{"shape",0.4f},{"osc2Wave",4},{"osc2Semi",-12},{"oscMix",0.35f},{"subLevel",0.4f},{"filterType",4},{"cutoff",420},{"reso",0.35f},{"envAmt",0.45f},{"fD",0.12f},{"aD",0.2f},{"aS",0.4f},{"aR",0.05f},{"drive",0.4f},{"sat",0.3f},{"polyMode",1},{"width",0.2f} },
          "cr", "Kratziger Mittenbass" },
        { "Help Roller", "Bass", Role::Bass, "Help Bass", { {"width",0.2f} },
          "zr", "Offbeat-Bass mit Drive, wie Help" },
        { "Faith Sub", "Bass", Role::Bass, nullptr, { {"osc1Wave",4},{"osc2Wave",0},{"oscMix",0.2f},{"subLevel",0.3f},{"cutoff",500},{"reso",0.15f},{"envAmt",0.15f},{"aA",0.003f},{"aD",0.4f},{"aS",0.85f},{"aR",0.08f},{"sat",0.3f},{"polyMode",2},{"glide",0.04f},{"pump",0.2f},{"width",0} },
          "sz", "Gehaltener Sub, wie Faith" },

        // ---------------- Hooks ----------------
        { "Careless Pluck", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",2},{"pulseWidth",0.3f},{"osc2Wave",0},{"osc2Semi",12},{"oscMix",0.2f},{"cutoff",650},{"reso",0.35f},{"envAmt",0.6f},{"fD",0.11f},{"fS",0},{"aD",0.22f},{"aS",0},{"aR",0.12f},{"delayMix",0.2f},{"delayMode",1},{"delayTime",5},{"delayFb",0.35f},{"reverbMix",0.15f},{"pump",0.45f},{"width",0.6f},{"subLevel",0} },
          "oz", "Dunkler Pluck, wie Too Cool To Be Careless" },
        { "Help Pluck", "Hooks", Role::Pluck, "Help Pluck", { {"pump",0.4f},{"width",0.7f} },
          "zo", "Pluck im Stil von Help" },
        { "Free Mind Hook", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",1},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.3f},{"filterType",1},{"cutoff",1100},{"reso",0.2f},{"envAmt",0.45f},{"fD",0.2f},{"fS",0.05f},{"aD",0.35f},{"aS",0},{"aR",0.2f},{"delayMix",0.18f},{"delayMode",1},{"delayTime",5},{"reverbMix",0.2f},{"pump",0.4f},{"width",0.7f},{"subLevel",0} },
          "q", "Runder Hook-Sound, wie Free Your Mind" },
        { "Night Organ Hook", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",5},{"osc2Wave",4},{"oscMix",0.3f},{"filterType",1},{"cutoff",1500},{"envAmt",0.3f},{"fD",0.12f},{"aD",0.4f},{"aS",0},{"aR",0.12f},{"reverbMix",0.2f},{"delayMix",0.15f},{"pump",0.4f},{"width",0.6f},{"subLevel",0},{"sat",0.3f} },
          "qo", "Kurze Orgel" },
        { "Worldwide Roll", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",0},{"osc2Wave",1},{"oscMix",0.3f},{"cutoff",1000},{"reso",0.4f},{"envAmt",0.55f},{"fD",0.12f},{"fS",0},{"aD",0.24f},{"aS",0},{"aR",0.05f},{"delayMix",0.12f},{"delayTime",3},{"reverbMix",0.1f},{"pump",0.5f},{"width",0.5f},{"subLevel",0} },
          "g", "Kurzer, trockener Pluck, wie Worldwide" },
        { "Rubber Roll", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",2},{"pulseWidth",0.25f},{"oscMix",0},{"cutoff",450},{"reso",0.55f},{"envAmt",0.7f},{"fD",0.09f},{"fS",0},{"aD",0.15f},{"aS",0},{"sat",0.2f},{"delayMix",0.1f},{"reverbMix",0.1f},{"pump",0.45f},{"width",0.5f},{"subLevel",0} },
          "go", "Gummiartiger Pluck" },
        { "Muted Mallet", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.3f},{"filterType",1},{"cutoff",1400},{"envAmt",0.3f},{"fD",0.08f},{"aD",0.18f},{"aS",0},{"aR",0.1f},{"pEnvAmt",1},{"pEnvDecay",0.01f},{"reverbMix",0.2f},{"delayMix",0.2f},{"delayMode",1},{"pump",0.35f},{"width",0.6f},{"subLevel",0} },
          "oq", "Gedämpftes Holz-Pluck, sparsam" },
        { "Faith Doublet", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",0},{"osc2Wave",0},{"osc2Detune",8},{"cutoff",1100},{"reso",0.3f},{"envAmt",0.5f},{"fD",0.14f},{"fS",0},{"aD",0.3f},{"aS",0},{"delayMix",0.15f},{"reverbMix",0.15f},{"pump",0.45f},{"width",0.6f},{"subLevel",0} },
          "z", "Weicher Pluck, wie Faith" },
        { "Vox Chop Hook", "Hooks", Role::Pluck, "Vox Chop Pluck", { {"pump",0.4f},{"width",0.6f},{"cutoff",3200} },
          "zg", "Gehackte Vocal-Silben" },
        { "Leading Tone Pluck", "Hooks", Role::Pluck, nullptr, { {"osc1Wave",9},{"shape",0.35f},{"oscMix",0},{"cutoff",900},{"reso",0.3f},{"envAmt",0.5f},{"fD",0.1f},{"fS",0},{"aD",0.2f},{"aS",0},{"delayMix",0.2f},{"delayMode",1},{"reverbMix",0.15f},{"pump",0.45f},{"width",0.6f},{"subLevel",0} },
          "o", "Sync-Pluck" },

        // ---------------- Stabs & Keys ----------------
        { "Dont You Organ", "Stabs & Keys", Role::Stabs, nullptr, { {"osc1Wave",5},{"osc2Wave",5},{"osc2Semi",12},{"oscMix",0.25f},{"filterType",1},{"cutoff",2200},{"envAmt",0.15f},{"aD",0.3f},{"aS",0.35f},{"aR",0.1f},{"chorus",0.15f},{"chorusMode",1},{"sat",0.2f},{"reverbMix",0.18f},{"delayMix",0.1f},{"pump",0.35f},{"width",0.7f},{"subLevel",0} },
          "d", "Orgel-Stab, wie Dont You Want My Love" },
        { "Night Piano Stab", "Stabs & Keys", Role::Stabs, nullptr, { {"osc1Wave",3},{"osc2Wave",1},{"osc2Semi",12},{"oscMix",0.2f},{"cutoff",2200},{"envAmt",0.35f},{"fD",0.25f},{"aD",0.6f},{"aS",0},{"aR",0.2f},{"keyTrack",0.5f},{"reverbMix",0.2f},{"delayMix",0.1f},{"pump",0.35f},{"width",0.7f},{"subLevel",0} },
          "d0", "House-Piano, kurze Akkorde" },
        { "Deep Dub Stab", "Stabs & Keys", Role::Stabs, "Dub Chord Stab", { {"cutoff",750},{"width",0.8f},{"pump",0.35f} },
          "0d", "Dunkler Akkord-Stab mit Echo" },
        { "Minor Seven Stab", "Stabs & Keys", Role::Stabs, "Deep House Stab", { {"cutoff",950},{"pump",0.35f},{"width",0.7f} },
          "0", "Klassischer Moll-Septakkord-Stab" },
        { "Help Stab", "Stabs & Keys", Role::Stabs, "Help Stab", { {"width",0.7f} },
          "0d", "Orgel-Stab im Stil von Help" },
        { "Rhodes Night", "Stabs & Keys", Role::Chords, "Rhodes Classic", { {"chorus",0.25f},{"width",0.8f},{"pump",0.25f},{"cutoff",2600} },
          "", "Weiches E-Piano, spielt typische Rhodes-Rhythmen", StyleRhodes },
        { "Pump Chords", "Stabs & Keys", Role::Chords, "Night Drive Chords", { {"unison",3},{"cutoff",900},{"pump",0.55f},{"width",0.8f} },
          "0", "Gepumpte Akkorde für den Break" },
        { "Warm Chord Memory", "Stabs & Keys", Role::Chords, "Vintage Chord Mem", { {"width",0.8f},{"pump",0.3f} },
          "0", "Analoge Akkorde mit Chorus" },

        // ---------------- Leads & Vocals ----------------
        { "Free Mind Lead", "Leads & Vocals", Role::Lead, nullptr, { {"osc1Wave",0},{"osc2Wave",1},{"oscMix",0.35f},{"filterType",6},{"cutoff",1000},{"reso",0.2f},{"envAmt",0.35f},{"fA",0.02f},{"fD",0.3f},{"fS",0.3f},{"aA",0.01f},{"aS",0.8f},{"aR",0.15f},{"polyMode",2},{"glide",0.05f},{"drift",0.3f},{"delayMix",0.2f},{"delayMode",1},{"reverbMix",0.2f},{"pump",0.3f},{"width",0.7f},{"subLevel",0} },
          "q", "Warmer Lead" },
        { "Dark Saw Lead", "Leads & Vocals", Role::Lead, "Dark Lead", { {"cutoff",950},{"width",0.7f},{"pump",0.3f} },
          "qz", "Dunkle Säge, gehaltene Töne" },
        { "Vox Hook", "Leads & Vocals", Role::Lead, "Vox Ee Lead", { {"cutoff",3500},{"width",0.7f},{"pump",0.3f} },
          "q", "Vokal-Synth wie eine Gesangsmelodie" },
        { "Night Whistle", "Leads & Vocals", Role::Lead, "Whistle", { {"width",0.7f},{"pump",0.2f} },
          "q", "Pfeifen mit Glide" },

        // ---------------- Pads & FX ----------------
        { "Dark Pad", "Flächen & FX", Role::Pad, "Dark Pad", { {"pump",0.35f},{"width",1.0f} }, "", "Dunkle Fläche für Breaks" },
        { "Night Strings", "Flächen & FX", Role::Pad, "Strings Night", { {"pump",0.3f},{"width",1.0f},{"cutoff",1600} }, "", "Streicher, gefiltert" },
        { "Noise Riser", "Flächen & FX", Role::FX, "Noise Riser", {}, "", "Rauschen, das sich aufbaut" },
        { "Impact Drop", "Flächen & FX", Role::FX, "Impact Drop", {}, "", "Einschlag für den Drop" },
    };
}
} // namespace

const std::vector<Preset>& presetLibrary()
{
    static const std::vector<Preset> lib = []
    {
        std::vector<Preset> out;
        // 1) the curated sounds, listed first
        for (auto& c : curatedList())
        {
            Preset p;
            p.name = c.name; p.category = "Tech House: " + juce::String::fromUTF8 (c.cat); p.role = c.role; p.style = c.style;
            p.families = (c.role == Role::Chords || c.role == Role::Pad || c.role == Role::FX) ? juce::String (c.fam) : juce::String ("t"); p.info = juce::String::fromUTF8 (c.info); p.curated = true;
            if (c.base != nullptr) p.values = archetypeValues (c.base);
            if (c.role == Role::Bass) for (auto id : { "delayMix", "reverbMix", "chorus" }) p.values[id] = 0.0f;
            {   // analog filter models (Surge XT): warm ladder for subby basses, OB-style 4-pole for hooks, chords and pads
                static const std::map<juce::String, float> analog {
                    { "Careless Sub", 4 }, { "Good Girl Rubber", 4 }, { "Worldwide Sub", 4 }, { "Free Mind Crawl", 4 },
                    { "Help Roller", 4 }, { "Faith Sub", 4 }, { "Rubber Roll", 4 },
                    { "Careless Pluck", 6 }, { "Help Pluck", 6 }, { "Worldwide Roll", 6 }, { "Faith Doublet", 6 },
                    { "Leading Tone Pluck", 6 }, { "Deep Dub Stab", 6 }, { "Minor Seven Stab", 6 }, { "Help Stab", 6 },
                    { "Pump Chords", 6 }, { "Warm Chord Memory", 6 }, { "Dark Saw Lead", 6 }, { "Dark Pad", 6 }, { "Night Strings", 6 } };
                auto it = analog.find (p.name);
                if (it != analog.end()) p.values["filterType"] = it->second;
            }
            for (auto& [k, v] : c.v) p.values[k] = v;
            {   // Splice analysis (20 tech house loops): clean mono sub or biting mid bass; hooks have no
                // low end, a band-pass / vowel tone instead of a dark low-pass, short notes and real width
                using KV = std::vector<std::pair<const char*, float>>;
                static const KV sub { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",0},{"oscMix",0.25f},{"subLevel",0},{"filterType",4},{"cutoff",420},{"reso",0},{"envAmt",0.1f},
                                      {"drive",0},{"sat",0.18f},{"aA",0.004f},{"aD",0.3f},{"aS",0.9f},{"aR",0.04f},{"width",0},{"chorus",0},{"unison",1} };
                static const KV mid { {"filterType",4},{"cutoff",1500},{"reso",0.25f},{"envAmt",0.3f},{"fD",0.15f},{"drive",0.6f},{"sat",0.35f},{"subLevel",0.35f},
                                      {"aA",0.003f},{"aS",0.85f},{"aR",0.04f},{"width",0.25f} };
                static const KV wah { {"filterType",2},{"cutoff",650},{"reso",0.5f},{"envAmt",0.45f},{"fA",0.01f},{"fD",0.18f},{"fS",0.2f},{"keyTrack",0.5f},
                                      {"lfoTarget",0},{"lfoShape",0},{"lfoRate",6},{"lfoDepth",0.18f},{"drive",0.1f},{"aA",0.002f},{"aD",0.2f},{"aS",0.15f},{"aR",0.05f},
                                      {"unison",2},{"uniDetune",0.12f},{"uniWidth",0.5f},{"width",1.0f},{"subLevel",0} };
                static const KV jack { {"filterType",2},{"cutoff",900},{"reso",0.3f},{"envAmt",0.35f},{"fD",0.12f},{"fS",0.1f},{"drive",0.35f},{"sat",0.3f},
                                       {"aA",0.002f},{"aD",0.2f},{"aS",0.15f},{"aR",0.04f},{"unison",2},{"uniDetune",0.15f},{"uniWidth",0.5f},{"width",1.0f},{"subLevel",0} };
                static const KV dub { {"filterType",2},{"cutoff",800},{"reso",0.25f},{"envAmt",0.3f},{"fD",0.15f},{"fS",0.1f},{"aA",0.002f},{"aD",0.18f},{"aS",0},{"aR",0.08f},
                                      {"delayMix",0.3f},{"delayFb",0.45f},{"delayTime",5},{"reverbMix",0.3f},{"width",1.4f},{"subLevel",0} };
                static const KV sine { {"osc1Wave",4},{"osc2Wave",3},{"osc2Semi",12},{"oscMix",0.2f},{"filterType",1},{"cutoff",6000},{"reso",0},{"envAmt",0},
                                       {"aA",0.003f},{"aD",0.25f},{"aS",0},{"aR",0.1f},{"delayMix",0.25f},{"delayMode",1},{"reverbMix",0.2f},{"width",1.2f},{"subLevel",0} };
                static const KV lead { {"filterType",2},{"cutoff",850},{"reso",0.35f},{"lfoTarget",0},{"lfoShape",0},{"lfoRate",9},{"lfoDepth",0.3f},{"drive",0.1f},
                                       {"width",1.3f},{"subLevel",0} };
                static const KV wide { {"width",1.3f},{"subLevel",0} };
                static const std::map<juce::String, const KV*> look {
                    { "Careless Sub", &sub }, { "Worldwide Sub", &sub }, { "Faith Sub", &sub }, { "Free Mind Crawl", &sub },
                    { "Careless Roller", &mid }, { "Good Girl Rubber", &mid }, { "Worldwide Growl", &mid }, { "Phrygian Grit", &mid }, { "Help Roller", &mid },
                    { "Careless Pluck", &wah }, { "Rubber Roll", &wah }, { "Worldwide Roll", &wah }, { "Help Pluck", &wah },
                    { "Free Mind Hook", &jack }, { "Leading Tone Pluck", &jack },
                    { "Deep Dub Stab", &dub }, { "Minor Seven Stab", &dub }, { "Help Stab", &dub }, { "Dont You Organ", &dub }, { "Night Organ Hook", &dub }, { "Night Piano Stab", &dub },
                    { "Faith Doublet", &sine }, { "Muted Mallet", &sine },
                    { "Free Mind Lead", &lead }, { "Dark Saw Lead", &lead },
                    { "Vox Chop Hook", &wide }, { "Vox Hook", &wide }, { "Night Whistle", &wide } };
                auto it = look.find (p.name);
                if (it != look.end()) for (auto& [k, v] : *it->second) p.values[k] = v;
            }
            if (! p.values.count ("velSens") || p.values["velSens"] < 0.7f) p.values["velSens"] = 0.7f;   // dynamics are part of the groove
            if (c.role == Role::Bass)
            {   // soft edges for dense 16th basslines: no filter tick on every retrigger
                if (! p.values.count ("fA")) p.values["fA"] = 0.006f;
                if (! p.values.count ("aA")) p.values["aA"] = 0.003f;
            }
            out.push_back (p);
        }
        // 2) the rest of the factory sounds as extras (no mechanical variations: quality over quantity)
        for (auto& a : archetypes())
        {
            if (juce::String (a.cat) == "Help-Vibe") continue;          // they live on as curated sounds
            Preset p; p.name = a.name; p.category = "Extras: " + juce::String::fromUTF8 (a.cat); p.role = a.role; p.values = a.v; p.style = a.style;
            for (auto& q : out) if (q.name == p.name) p.name << " (Extra)";
            out.push_back (p);
        }
        // level-match all presets
        const auto& trims = presetTrims();
        for (auto& p : out)
        {
            auto it = trims.find (p.name);
            const float base = p.values.count ("volume") ? p.values["volume"] : -6.0f;
            p.values["volume"] = juce::jlimit (-36.0f, 6.0f, base + (it != trims.end() ? it->second : 0.0f));
        }
        return out;
    }();
    return lib;
}

juce::StringArray presetCategories()
{
    juce::StringArray c;
    for (auto& p : presetLibrary()) c.addIfNotAlreadyThere (p.category);
    return c;
}
} // namespace ns
