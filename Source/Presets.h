#pragma once
#include <map>
#include "Params.h"

namespace ns
{
struct Preset
{
    juce::String name, category;
    Role role = Role::Pluck;
    std::map<juce::String, float> values;   // real (not normalised) values; missing = default
    int style = 0;                           // ns::Style: instrument-specific pattern family
    juce::String families;                   // riff families that fit this sound (empty = all)
    juce::String info;                       // one line: what it is and where it comes from
    bool curated = false;                    // hand-finished "Tech House" sounds, listed first
};

/** The factory library: hand-designed archetypes plus musical variations of each. */
const std::vector<Preset>& presetLibrary();
juce::StringArray presetCategories();
} // namespace ns
