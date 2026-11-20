#pragma once

#include <vector>

// Preset values are in plain units (Hz, seconds, 0..1, choice index, 0/1 for switches).
// Anything a preset does not list stays at its default.
struct PresetValue
{
    const char* id;
    float value;
};

struct Preset
{
    const char* name;
    std::vector<PresetValue> values;
};

const std::vector<Preset>& factoryPresets();
