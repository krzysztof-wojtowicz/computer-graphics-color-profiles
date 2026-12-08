#pragma once

#include "color/Vec3.h"

namespace color {

// CIE xy chromaticity coordinates.
struct Chromaticity {
    double x = 0.0;
    double y = 0.0;
};

// xy -> XYZ with Y = 1. Requires y > 0.
constexpr Vec3 toXyz(const Chromaticity& c) {
    return {c.x / c.y, 1.0, (1.0 - c.x - c.y) / c.y};
}

}  // namespace color
