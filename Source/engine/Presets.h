// Factory presets: each one lists only the parameters it changes from the defaults.
#pragma once

#include "Params.h"

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace vl
{
struct Preset
{
    std::string name;
    std::string category;
    std::vector<std::pair<int, float>> values;   // (param index, value)
};

const std::vector<Preset>& factoryPresets();
std::array<float, NumParams> defaultValues();
std::array<float, NumParams> presetValues (int index);   // defaults with the preset applied
} // namespace vl
