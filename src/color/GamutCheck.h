#pragma once

#include <algorithm>

#include "color/Vec3.h"

namespace color {

// True if every channel of the linear RGB value lies in [0, 1] (within eps).
constexpr bool isInGamut(const Vec3& rgb, double eps = 1e-4) {
    auto ok = [eps](double v) { return v >= -eps && v <= 1.0 + eps; };
    return ok(rgb.x) && ok(rgb.y) && ok(rgb.z);
}

// Clamps every channel to [0, 1].
constexpr Vec3 clip(const Vec3& rgb) {
    auto c = [](double v) { return std::clamp(v, 0.0, 1.0); };
    return {c(rgb.x), c(rgb.y), c(rgb.z)};
}

}  // namespace color
