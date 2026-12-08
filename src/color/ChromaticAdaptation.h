#pragma once

#include "color/Chromaticity.h"
#include "color/Mat3.h"

namespace color {

// Bradford chromatic adaptation: XYZ under the source white -> XYZ under the destination white.
// Identity when both whites are equal.
inline Mat3 bradfordAdaptation(const Chromaticity& srcWhite, const Chromaticity& dstWhite) {
    if (srcWhite.x == dstWhite.x && srcWhite.y == dstWhite.y) return Mat3::identity();

    Mat3 ma;
    ma.m[0][0] = 0.8951;  ma.m[0][1] = 0.2664;  ma.m[0][2] = -0.1614;
    ma.m[1][0] = -0.7502; ma.m[1][1] = 1.7135;  ma.m[1][2] = 0.0367;
    ma.m[2][0] = 0.0389;  ma.m[2][1] = -0.0685; ma.m[2][2] = 1.0296;

    const Vec3 s = ma * toXyz(srcWhite);
    const Vec3 d = ma * toXyz(dstWhite);
    return ma.inverse() * Mat3::diag(d.x / s.x, d.y / s.y, d.z / s.z) * ma;
}

}  // namespace color
