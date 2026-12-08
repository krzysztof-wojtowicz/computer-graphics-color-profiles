#include <gtest/gtest.h>

#include "color/Mat3.h"

using color::Mat3;
using color::Vec3;

namespace {
Mat3 sample() {
    Mat3 a;
    const double v[3][3] = {{2, -1, 0}, {1, 3, 4}, {0, 5, -2}};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) a.m[i][j] = v[i][j];
    return a;
}
}  // namespace

TEST(Mat3Test, InverseRoundTripIsIdentity) {
    const Mat3 a = sample();
    const Mat3 p = a * a.inverse();
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) EXPECT_NEAR(p.m[i][j], i == j ? 1.0 : 0.0, 1e-12);
}

TEST(Mat3Test, Determinant) {
    EXPECT_NEAR(sample().determinant(), 2 * (3 * -2 - 4 * 5) - (-1) * (1 * -2 - 0) + 0, 1e-12);
    EXPECT_DOUBLE_EQ(Mat3::identity().determinant(), 1.0);
    EXPECT_DOUBLE_EQ(Mat3::diag(2, 3, 4).determinant(), 24.0);
}

TEST(Mat3Test, SingularInverseIsZero) {
    const Mat3 z;
    EXPECT_DOUBLE_EQ(z.determinant(), 0.0);
    EXPECT_DOUBLE_EQ(z.inverse().m[1][1], 0.0);
}

TEST(Mat3Test, MatrixVectorProduct) {
    const Vec3 r = Mat3::diag(2, 3, 4) * Vec3(1, 1, 1);
    EXPECT_DOUBLE_EQ(r.x, 2.0);
    EXPECT_DOUBLE_EQ(r.y, 3.0);
    EXPECT_DOUBLE_EQ(r.z, 4.0);
}

TEST(Mat3Test, IdentityIsNeutralForProduct) {
    const Mat3 a = sample();
    const Mat3 p = Mat3::identity() * a;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) EXPECT_DOUBLE_EQ(p.m[i][j], a.m[i][j]);
}
