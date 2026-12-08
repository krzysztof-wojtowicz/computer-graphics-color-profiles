#include <gtest/gtest.h>

#include <cstdint>
#include <random>

#include "color/ChromaticAdaptation.h"
#include "color/Converter.h"
#include "color/GamutCheck.h"
#include "color/Presets.h"

using namespace color;

namespace {

ColorProfile preset(const char* name) { return *findPreset(name); }

ImageBuffer gradientImage() {
    ImageBuffer img(256, 1);
    for (int x = 0; x < 256; ++x) {
        auto* p = img.pixel(x, 0);
        p[0] = p[1] = p[2] = static_cast<std::uint8_t>(x);
    }
    return img;
}

ImageBuffer randomImage(int w, int h, unsigned seed) {
    ImageBuffer img(w, h);
    std::mt19937 rng(seed);
    for (auto& b : img.data) b = static_cast<std::uint8_t>(rng() & 0xFF);
    return img;
}

ImageBuffer cubeImage(int steps) {
    ImageBuffer img(steps * steps * steps, 1);
    int i = 0;
    for (int r = 0; r < steps; ++r)
        for (int g = 0; g < steps; ++g)
            for (int b = 0; b < steps; ++b) {
                auto* p = img.pixel(i++, 0);
                p[0] = static_cast<std::uint8_t>(r * 255 / (steps - 1));
                p[1] = static_cast<std::uint8_t>(g * 255 / (steps - 1));
                p[2] = static_cast<std::uint8_t>(b * 255 / (steps - 1));
            }
    return img;
}

}  // namespace

TEST(ConverterTest, GamutCheckAndClip) {
    EXPECT_TRUE(isInGamut({0.0, 0.5, 1.0}));
    EXPECT_TRUE(isInGamut({-1e-6, 0.5, 1.0 + 1e-6}, 1e-4));
    EXPECT_FALSE(isInGamut({-0.01, 0.5, 0.5}, 1e-4));
    EXPECT_FALSE(isInGamut({0.5, 1.01, 0.5}, 1e-4));
    const Vec3 c = clip({-0.5, 0.3, 1.7});
    EXPECT_DOUBLE_EQ(c.x, 0.0);
    EXPECT_DOUBLE_EQ(c.y, 0.3);
    EXPECT_DOUBLE_EQ(c.z, 1.0);
}

TEST(ConverterTest, BradfordIdentityForEqualWhites) {
    const Mat3 m = bradfordAdaptation({0.3127, 0.3290}, {0.3127, 0.3290});
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) EXPECT_DOUBLE_EQ(m.m[i][j], i == j ? 1.0 : 0.0);
}

TEST(ConverterTest, BradfordMapsD65WhiteToD50White) {
    const Chromaticity d65 = findIlluminant("D65")->xy;
    const Chromaticity d50 = findIlluminant("D50")->xy;
    const Vec3 out = bradfordAdaptation(d65, d50) * toXyz(d65);
    const Vec3 expected = toXyz(d50);
    EXPECT_NEAR(out.x, expected.x, 1e-9);
    EXPECT_NEAR(out.y, expected.y, 1e-9);
    EXPECT_NEAR(out.z, expected.z, 1e-9);
}

TEST(ConverterTest, IdenticalProfilesGiveExactIdentity) {
    const ImageBuffer gray = gradientImage();
    const ImageBuffer rnd = randomImage(64, 64, 42);
    for (const auto& p : presetProfiles()) {
        for (GamutMode mode : {GamutMode::Highlight, GamutMode::Approximate}) {
            const Converter conv(p, p, mode);
            const auto g = conv.convert(gray);
            EXPECT_EQ(g.image.data, gray.data) << p.name;
            EXPECT_EQ(g.outOfGamutCount, 0u) << p.name;
            const auto r = conv.convert(rnd);
            EXPECT_EQ(r.image.data, rnd.data) << p.name;
            EXPECT_EQ(r.outOfGamutCount, 0u) << p.name;
        }
    }
}

TEST(ConverterTest, SrgbToWideGamutAllInGamut) {
    const Converter conv(preset("sRGB"), preset("Wide Gamut"), GamutMode::Highlight);
    const auto res = conv.convert(cubeImage(17));
    EXPECT_EQ(res.outOfGamutCount, 0u);
}

TEST(ConverterTest, WideGamutGreenIsOutOfSrgbGamut) {
    ImageBuffer img(1, 1);
    img.pixel(0, 0)[0] = 0;
    img.pixel(0, 0)[1] = 255;
    img.pixel(0, 0)[2] = 0;
    const Converter conv(preset("Wide Gamut"), preset("sRGB"), GamutMode::Highlight);
    const auto res = conv.convert(img);
    EXPECT_EQ(res.outOfGamutCount, 1u);
    EXPECT_EQ(res.outOfGamut[0], 1);
}

TEST(ConverterTest, ApproximateModeStaysInRangeAndUsesNoHighlight) {
    const ImageBuffer img = cubeImage(17);
    const Converter conv(preset("Wide Gamut"), preset("sRGB"), GamutMode::Approximate, {255, 0, 255});
    const auto res = conv.convert(img);
    ASSERT_GT(res.outOfGamutCount, 0u);
    EXPECT_EQ(res.image.data.size(), img.data.size());
    // Out-of-gamut pixels are clipped, not painted with the highlight color:
    // pure Wide Gamut green clips to sRGB green-ish (G = 255, R and B = 0).
    ImageBuffer green(1, 1);
    green.pixel(0, 0)[1] = 255;
    const auto g = conv.convert(green);
    EXPECT_EQ(g.image.pixel(0, 0)[0], 0);
    EXPECT_EQ(g.image.pixel(0, 0)[1], 255);
    EXPECT_EQ(g.image.pixel(0, 0)[2], 0);
}

TEST(ConverterTest, HighlightModePaintsExactlyMaskedPixels) {
    const ImageBuffer img = randomImage(48, 48, 7);
    const ColorProfile src = preset("Wide Gamut"), dst = preset("sRGB");
    const Rgb8 hl{10, 200, 30};
    const auto highlighted = Converter(src, dst, GamutMode::Highlight, hl).convert(img);
    const auto approx = Converter(src, dst, GamutMode::Approximate).convert(img);

    ASSERT_GT(highlighted.outOfGamutCount, 0u);
    EXPECT_EQ(highlighted.outOfGamut, approx.outOfGamut);
    for (std::size_t i = 0; i < img.pixelCount(); ++i) {
        const std::uint8_t* h = &highlighted.image.data[i * 3];
        const std::uint8_t* a = &approx.image.data[i * 3];
        if (highlighted.outOfGamut[i]) {
            EXPECT_EQ(h[0], hl.r);
            EXPECT_EQ(h[1], hl.g);
            EXPECT_EQ(h[2], hl.b);
        } else {
            EXPECT_EQ(h[0], a[0]);
            EXPECT_EQ(h[1], a[1]);
            EXPECT_EQ(h[2], a[2]);
        }
    }
}

TEST(ConverterTest, CountMatchesMask) {
    const auto res = Converter(preset("ProPhoto"), preset("sRGB")).convert(randomImage(40, 30, 3));
    std::size_t n = 0;
    for (auto v : res.outOfGamut) n += v;
    EXPECT_EQ(res.outOfGamutCount, n);
    EXPECT_GT(n, 0u);
}

TEST(ConverterTest, ConvertRowsInPartsEqualsConvert) {
    const ImageBuffer img = randomImage(33, 20, 11);
    const Converter conv(preset("Adobe RGB (1998)"), preset("Apple RGB"));
    const auto whole = conv.convert(img);

    auto parts = Converter::prepareResult(img);
    std::size_t n = conv.convertRows(img, 0, 7, parts);
    n += conv.convertRows(img, 7, 20, parts);
    parts.outOfGamutCount = n;
    EXPECT_EQ(parts.image.data, whole.image.data);
    EXPECT_EQ(parts.outOfGamut, whole.outOfGamut);
    EXPECT_EQ(parts.outOfGamutCount, whole.outOfGamutCount);
}
