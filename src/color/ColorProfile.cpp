#include "color/ColorProfile.h"

namespace color {

Mat3 ColorProfile::rgbToXyz() const {
    const Mat3 primaries = Mat3::fromColumns(toXyz(red), toXyz(green), toXyz(blue));
    const Vec3 s = primaries.inverse() * toXyz(white);
    return Mat3::fromColumns(toXyz(red) * s.x, toXyz(green) * s.y, toXyz(blue) * s.z);
}

Mat3 ColorProfile::xyzToRgb() const {
    return rgbToXyz().inverse();
}

}  // namespace color
