#pragma once

#include <optional>
#include <string>
#include <vector>

#include "color/ColorProfile.h"

namespace color {

struct Illuminant {
    std::string name;
    Chromaticity xy;
};

const std::vector<ColorProfile>& presetProfiles();
const std::vector<Illuminant>& illuminants();

// Lookup by exact name; std::nullopt if not found.
std::optional<ColorProfile> findPreset(const std::string& name);
std::optional<Illuminant> findIlluminant(const std::string& name);

}  // namespace color
