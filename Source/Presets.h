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
};

/** The factory library: hand-designed archetypes plus musical variations of each. */
const std::vector<Preset>& presetLibrary();
juce::StringArray presetCategories();
} // namespace ns
