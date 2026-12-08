#include <gtest/gtest.h>

#include "color/Chromaticity.h"

TEST(ChromaticityTest, XyToXyzHasUnitY) {
    const auto v = color::toXyz({0.3127, 0.3290});
    EXPECT_DOUBLE_EQ(v.y, 1.0);
    EXPECT_NEAR(v.x, 0.9505, 1e-3);
    EXPECT_NEAR(v.z, 1.0891, 1e-3);
}

TEST(ChromaticityTest, EqualEnergyWhite) {
    const auto v = color::toXyz({1.0 / 3.0, 1.0 / 3.0});
    EXPECT_NEAR(v.x, 1.0, 1e-12);
    EXPECT_NEAR(v.z, 1.0, 1e-12);
}
