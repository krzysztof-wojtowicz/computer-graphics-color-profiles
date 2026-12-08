#pragma once

#include <string>

#include "color/Chromaticity.h"
#include "color/Mat3.h"

namespace color {

struct ColorProfile {
    std::string name;
    double gamma = 2.2;
    Chromaticity white;
    Chromaticity red;
    Chromaticity green;
    Chromaticity blue;

    // Linear RGB -> XYZ (white has Y = 1). Columns are S_c * XYZ_c of the primaries.
    Mat3 rgbToXyz() const;
    // XYZ -> linear RGB (inverse of rgbToXyz()).
    Mat3 xyzToRgb() const;
};

}  // namespace color
