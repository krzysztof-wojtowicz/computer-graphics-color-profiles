#include <gtest/gtest.h>

#include "color/SpectralLocus.h"

TEST(SpectralLocusTest, HasExpectedWavelengths) {
    const auto& l = color::spectralLocus();
    ASSERT_EQ(l.size(), 65u);
    for (std::size_t i = 0; i < l.size(); ++i) {
        EXPECT_EQ(l[i].wavelengthNm, 380 + 5 * static_cast<int>(i));
    }
}

TEST(SpectralLocusTest, CoordinatesAreSane) {
    for (const auto& p : color::spectralLocus()) {
        EXPECT_GE(p.x, 0.0);
        EXPECT_LE(p.x, 1.0);
        EXPECT_GE(p.y, 0.0);
        EXPECT_LE(p.y, 1.0);
        EXPECT_LE(p.x + p.y, 1.0);
    }
}

TEST(SpectralLocusTest, SpotValues) {
    const auto& l = color::spectralLocus();
    EXPECT_NEAR(l.front().x, 0.1741, 1e-3);
    EXPECT_NEAR(l.front().y, 0.0050, 1e-3);
    EXPECT_EQ(l[28].wavelengthNm, 520);
    EXPECT_NEAR(l[28].x, 0.0743, 1e-3);
    EXPECT_NEAR(l[28].y, 0.8338, 1e-3);
    EXPECT_NEAR(l.back().x, 0.7347, 1e-3);
    EXPECT_NEAR(l.back().y, 0.2653, 1e-3);
}
