#pragma once

#include "color/Chromaticity.h"
#include "color/Mat3.h"

namespace color {

// Bradford chromatic adaptation: XYZ under the source white -> XYZ under the destination white.
// Lecture slide 43: Bradford = M_A^-1 * diag(R_dw/R_sw, G_dw/G_sw, B_dw/B_sw) * M_A, with M_A and M_A^-1
// exactly as printed there. Identity when both whites are equal.
inline Mat3 bradfordAdaptation(const Chromaticity& srcWhite, const Chromaticity& dstWhite) {
    if (srcWhite.x == dstWhite.x && srcWhite.y == dstWhite.y) return Mat3::identity();

    Mat3 ma;
    ma.m[0][0] = 0.8951;  ma.m[0][1] = 0.2664;  ma.m[0][2] = -0.1614;
    ma.m[1][0] = -0.7502; ma.m[1][1] = 1.7135;  ma.m[1][2] = 0.0367;
    ma.m[2][0] = 0.0389;  ma.m[2][1] = -0.0685; ma.m[2][2] = 1.0296;

    Mat3 maInv;
    maInv.m[0][0] = 0.9870;  maInv.m[0][1] = -0.1471; maInv.m[0][2] = 0.1600;
    maInv.m[1][0] = 0.4323;  maInv.m[1][1] = 0.5184;  maInv.m[1][2] = 0.0493;
    maInv.m[2][0] = -0.0085; maInv.m[2][1] = 0.0400;  maInv.m[2][2] = 0.9685;

    const Vec3 s = ma * toXyz(srcWhite);  // (R_sw, G_sw, B_sw)
    const Vec3 d = ma * toXyz(dstWhite);  // (R_dw, G_dw, B_dw)
    return maInv * Mat3::diag(d.x / s.x, d.y / s.y, d.z / s.z) * ma;
}

}  // namespace color
