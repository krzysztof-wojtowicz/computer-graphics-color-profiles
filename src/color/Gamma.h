#pragma once

#include <cmath>

namespace color {

// Pure power-law transfer function (no linear toe, unlike the real sRGB curve).

// encoded -> linear, both in [0, 1]
inline double gammaDecode(double encoded, double gamma) { return std::pow(encoded, gamma); }

// linear -> encoded, both in [0, 1]
inline double gammaEncode(double linear, double gamma) { return std::pow(linear, 1.0 / gamma); }

}  // namespace color
