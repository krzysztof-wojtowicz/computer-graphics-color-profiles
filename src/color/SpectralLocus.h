#pragma once

#include <vector>

namespace color {

// One point of the CIE 1931 2-degree spectral locus.
struct LocusPoint {
    int wavelengthNm;
    double x;
    double y;
};

// Chromaticities of monochromatic light, 380-700 nm in 5 nm steps (65 points),
// computed from the CIE 1931 colour matching functions: x = X / (X + Y + Z), y = Y / (X + Y + Z).
const std::vector<LocusPoint>& spectralLocus();

}  // namespace color
