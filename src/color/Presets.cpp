#include "color/Presets.h"

namespace color {

const std::vector<Illuminant>& illuminants() {
    static const std::vector<Illuminant> list = {
        {"A", {0.44757, 0.40745}},
        {"C", {0.31006, 0.31616}},
        {"D50", {0.3457, 0.3585}},
        {"D55", {0.33242, 0.34743}},
        {"D65", {0.3127, 0.3290}},
        {"D75", {0.29902, 0.31485}},
        {"E", {1.0 / 3.0, 1.0 / 3.0}},
    };
    return list;
}

const std::vector<ColorProfile>& presetProfiles() {
    static const Chromaticity d50{0.3457, 0.3585};
    static const Chromaticity d65{0.3127, 0.3290};
    static const Chromaticity c{0.31006, 0.31616};
    static const Chromaticity e{1.0 / 3.0, 1.0 / 3.0};
    static const std::vector<ColorProfile> list = {
        {"sRGB", 2.2, d65, {0.64, 0.33}, {0.30, 0.60}, {0.15, 0.06}},
        {"Adobe RGB (1998)", 2.2, d65, {0.64, 0.33}, {0.21, 0.71}, {0.15, 0.06}},
        {"Apple RGB", 1.8, d65, {0.625, 0.34}, {0.28, 0.595}, {0.155, 0.07}},
        {"CIE RGB", 2.2, e, {0.735, 0.265}, {0.274, 0.717}, {0.167, 0.009}},
        {"Wide Gamut", 1.2, d50, {0.7347, 0.2653}, {0.1152, 0.8264}, {0.1566, 0.0177}},
        {"ProPhoto", 1.8, d50, {0.7347, 0.2653}, {0.1596, 0.8404}, {0.0366, 0.0001}},
        {"PAL/SECAM", 2.2, d65, {0.64, 0.33}, {0.29, 0.60}, {0.15, 0.06}},
        {"NTSC (1953)", 2.2, c, {0.67, 0.33}, {0.21, 0.71}, {0.14, 0.08}},
    };
    return list;
}

std::optional<ColorProfile> findPreset(const std::string& name) {
    for (const auto& p : presetProfiles())
        if (p.name == name) return p;
    return std::nullopt;
}

std::optional<Illuminant> findIlluminant(const std::string& name) {
    for (const auto& i : illuminants())
        if (i.name == name) return i;
    return std::nullopt;
}

}  // namespace color
