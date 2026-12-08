#include <gtest/gtest.h>
#include <cmath>

#include "color/Presets.h"

using namespace color;

TEST(ColorProfileTest, SrgbMatrixMatchesReference) {
    const Mat3 m = findPreset("sRGB")->rgbToXyz();
    const double ref[3][3] = {{0.4124, 0.3576, 0.1805}, {0.2126, 0.7152, 0.0722}, {0.0193, 0.1192, 0.9505}};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) EXPECT_NEAR(m.m[i][j], ref[i][j], 1e-3) << i << "," << j;
}

TEST(ColorProfileTest, WhiteMapsToWhitePointWithUnitY) {
    for (const auto& p : presetProfiles()) {
        const Vec3 xyz = p.rgbToXyz() * Vec3(1, 1, 1);
        const Vec3 w = toXyz(p.white);
        EXPECT_NEAR(xyz.x, w.x, 1e-9) << p.name;
        EXPECT_NEAR(xyz.y, 1.0, 1e-9) << p.name;
        EXPECT_NEAR(xyz.z, w.z, 1e-9) << p.name;
    }
}

TEST(ColorProfileTest, EveryPresetIsInvertible) {
    for (const auto& p : presetProfiles()) {
        const Mat3 m = p.rgbToXyz();
        EXPECT_GT(std::abs(m.determinant()), 1e-6) << p.name;
        const Mat3 id = m * p.xyzToRgb();
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) EXPECT_NEAR(id.m[i][j], i == j ? 1.0 : 0.0, 1e-9) << p.name;
    }
}
