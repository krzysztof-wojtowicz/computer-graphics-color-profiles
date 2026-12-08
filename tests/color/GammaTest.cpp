#include <gtest/gtest.h>

#include "color/Gamma.h"

TEST(GammaTest, EncodeDecodeIsIdentity) {
    for (double g : {1.2, 1.8, 2.2}) {
        for (int i = 0; i <= 20; ++i) {
            const double v = i / 20.0;
            EXPECT_NEAR(color::gammaEncode(color::gammaDecode(v, g), g), v, 1e-12);
            EXPECT_NEAR(color::gammaDecode(color::gammaEncode(v, g), g), v, 1e-12);
        }
    }
}

TEST(GammaTest, EndpointsAreFixed) {
    EXPECT_DOUBLE_EQ(color::gammaDecode(0.0, 2.2), 0.0);
    EXPECT_DOUBLE_EQ(color::gammaDecode(1.0, 2.2), 1.0);
}
