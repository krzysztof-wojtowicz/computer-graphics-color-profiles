#include "color/Presets.h"

namespace color {

// All values from the lecture "Barwa w grafice komputerowej" (05_kolor.pdf).

// Slide 42: illuminants, CIE XYZ 1931 x, y.
const std::vector<Illuminant>& illuminants() {
    static const std::vector<Illuminant> list = {
        {"A", {0.44757, 0.40744}},
        {"B", {0.34840, 0.35160}},
        {"C", {0.31006, 0.31615}},
        {"D50", {0.34567, 0.35850}},
        {"D55", {0.33242, 0.34743}},
        {"D65", {0.31273, 0.32902}},
        {"D75", {0.29902, 0.31485}},
        {"9300K", {0.28480, 0.29320}},
        {"E", {1.0 / 3.0, 1.0 / 3.0}},
        {"F2", {0.37207, 0.37512}},
        {"F7", {0.31285, 0.32918}},
        {"F11", {0.38054, 0.37691}},
    };
    return list;
}

// Slides 47-51: standard color spaces (primaries, white point, gamma).
const std::vector<ColorProfile>& presetProfiles() {
    static const Chromaticity d50{0.34567, 0.35850};
    static const Chromaticity d65{0.31273, 0.32902};
    static const Chromaticity e{1.0 / 3.0, 1.0 / 3.0};
    static const std::vector<ColorProfile> list = {
        {"sRGB", 2.2, d65, {0.64, 0.33}, {0.30, 0.60}, {0.15, 0.06}},
        {"Adobe RGB (1998)", 2.2, d65, {0.64, 0.33}, {0.21, 0.71}, {0.15, 0.06}},
        {"Apple RGB", 1.8, d65, {0.625, 0.34}, {0.28, 0.595}, {0.155, 0.07}},
        {"CIE RGB", 2.2, e, {0.735, 0.265}, {0.274, 0.717}, {0.167, 0.007}},
        {"Wide Gamut", 1.2, d50, {0.7347, 0.2653}, {0.1152, 0.8264}, {0.1566, 0.0177}},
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
