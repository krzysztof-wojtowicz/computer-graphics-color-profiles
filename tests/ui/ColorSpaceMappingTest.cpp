#include <cmath>

#include <QColorSpace>

#include <gtest/gtest.h>

#include "color/Presets.h"
#include "ui/ColorSpaceMapping.h"

namespace {

void expectSameProfile(const color::ColorProfile& a, const color::ColorProfile& b) {
    EXPECT_NEAR(a.gamma, b.gamma, 1e-3);
    EXPECT_NEAR(a.white.x, b.white.x, 1e-3);
    EXPECT_NEAR(a.white.y, b.white.y, 1e-3);
    EXPECT_NEAR(a.red.x, b.red.x, 1e-3);
    EXPECT_NEAR(a.red.y, b.red.y, 1e-3);
    EXPECT_NEAR(a.green.x, b.green.x, 1e-3);
    EXPECT_NEAR(a.green.y, b.green.y, 1e-3);
    EXPECT_NEAR(a.blue.x, b.blue.x, 1e-3);
    EXPECT_NEAR(a.blue.y, b.blue.y, 1e-3);
}

void expectRoundTrip(const std::string& presetName) {
    const auto preset = color::findPreset(presetName);
    ASSERT_TRUE(preset.has_value());
    const QColorSpace cs = colorSpaceFromProfile(*preset);
    ASSERT_TRUE(cs.isValid());
    const auto back = profileFromColorSpace(cs);
    ASSERT_TRUE(back.has_value());
    expectSameProfile(*back, *preset);
}

}  // namespace

TEST(ColorSpaceMappingTest, RoundTripSRgb) { expectRoundTrip("sRGB"); }
TEST(ColorSpaceMappingTest, RoundTripAdobeRgb) { expectRoundTrip("Adobe RGB (1998)"); }

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
TEST(ColorSpaceMappingTest, RoundTripCustomProfiles) {
    expectRoundTrip("Wide Gamut");
    expectRoundTrip("CIE RGB");
    expectRoundTrip("Apple RGB");
}
#endif

TEST(ColorSpaceMappingTest, NamedColorSpaces) {
    const auto adobe = profileFromColorSpace(QColorSpace(QColorSpace::AdobeRgb));
    ASSERT_TRUE(adobe.has_value());
    expectSameProfile(*adobe, *color::findPreset("Adobe RGB (1998)"));

    const auto p3 = profileFromColorSpace(QColorSpace(QColorSpace::DisplayP3));
    ASSERT_TRUE(p3.has_value());
    EXPECT_NEAR(p3->red.x, 0.680, 1e-3);
    EXPECT_NEAR(p3->green.y, 0.690, 1e-3);
    EXPECT_NEAR(p3->white.x, 0.3127, 1e-3);

    const auto proPhoto = profileFromColorSpace(QColorSpace(QColorSpace::ProPhotoRgb));
    ASSERT_TRUE(proPhoto.has_value());
    EXPECT_EQ(proPhoto->name, "Embedded: ProPhoto");
    EXPECT_NEAR(proPhoto->green.x, 0.1596, 1e-4);
    EXPECT_NEAR(proPhoto->white.x, 0.34567, 1e-4);
    EXPECT_NEAR(proPhoto->gamma, 1.8, 1e-9);
    const QColorSpace back = colorSpaceFromProfile(*proPhoto);
    EXPECT_EQ(back.primaries(), QColorSpace::Primaries::ProPhotoRgb);

    const auto linear = profileFromColorSpace(QColorSpace(QColorSpace::SRgbLinear));
    ASSERT_TRUE(linear.has_value());
    EXPECT_NEAR(linear->gamma, 1.0, 1e-9);
}

TEST(ColorSpaceMappingTest, InvalidOrUnmappableGivesNothing) {
    EXPECT_FALSE(profileFromColorSpace(QColorSpace()).has_value());
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)  // QColorSpace::Bt2100Pq was added in Qt 6.8
    EXPECT_FALSE(profileFromColorSpace(QColorSpace(QColorSpace::Bt2100Pq)).has_value());
#endif
}
