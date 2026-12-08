#include <gtest/gtest.h>

#include <cstdint>
#include <random>
#include <string>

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
    const Mat3 m = bradfordAdaptation({0.31273, 0.32902}, {0.31273, 0.32902});
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) EXPECT_DOUBLE_EQ(m.m[i][j], i == j ? 1.0 : 0.0);
}

TEST(ConverterTest, BradfordMapsD65WhiteToD50White) {
    const Chromaticity d65 = findIlluminant("D65")->xy;
    const Chromaticity d50 = findIlluminant("D50")->xy;
    const Vec3 out = bradfordAdaptation(d65, d50) * toXyz(d65);
    const Vec3 expected = toXyz(d50);
    // The lecture's M_A^-1 is printed with 4 decimals, so the mapping is exact only to ~1e-4.
    EXPECT_NEAR(out.x, expected.x, 5e-4);
    EXPECT_NEAR(out.y, expected.y, 5e-4);
    EXPECT_NEAR(out.z, expected.z, 5e-4);
}

// Lecture slide 44: precomputed Bradford matrices between illuminants.
TEST(ConverterTest, BradfordMatchesLectureTables) {
    struct Case {
        const char* src;
        const char* dst;
        double m[3][3];
    };
    const Case cases[] = {
        {"A", "C", {{0.8530, -0.1130, 0.4404}, {-0.1239, 1.0854, 0.1426}, {0.0912, -0.1554, 3.4776}}},
        {"C", "A", {{1.2040, 0.1030, -0.1567}, {0.1407, 0.9280, -0.0559}, {-0.0253, 0.0388, 0.2892}}},
        {"C", "D50", {{1.0377, 0.0154, -0.0583}, {0.0171, 1.0057, -0.0189}, {-0.0120, 0.0204, 0.6906}}},
        {"D50", "C", {{0.9649, -0.0164, 0.0810}, {-0.0161, 0.9941, 0.0258}, {0.0173, -0.0297, 1.4486}}},
        {"D50", "D65", {{0.9556, -0.0230, 0.0632}, {-0.0283, 1.0099, 0.0210}, {0.0123, -0.0205, 1.3299}}},
        {"D65", "D50", {{1.0478, 0.0229, -0.0501}, {0.0295, 0.9905, -0.0171}, {-0.0092, 0.0150, 0.7521}}},
        {"A", "D50", {{0.8779, -0.0915, 0.2566}, {-0.1117, 1.0925, 0.0852}, {0.0502, -0.0838, 2.3994}}},
        {"D50", "A", {{1.1574, 0.0872, -0.1269}, {0.1199, 0.9219, -0.0456}, {-0.0200, 0.0304, 0.4178}}},
        {"A", "D65", {{0.8447, -0.1179, 0.3948}, {-0.1366, 1.1042, 0.1292}, {0.0799, -0.1349, 3.1924}}},
        {"D65", "A", {{1.2165, 0.1110, -0.1549}, {0.1533, 0.9152, -0.0560}, {-0.0239, 0.0359, 0.3148}}},
        {"C", "D65", {{0.9904, -0.0072, -0.0116}, {-0.0124, 1.0156, -0.0029}, {-0.0036, 0.0068, 0.9182}}},
        {"D65", "C", {{1.0098, 0.0070, 0.0128}, {0.0123, 0.9847, 0.0033}, {0.0038, -0.0072, 1.0892}}},
    };
    for (const auto& c : cases) {
        SCOPED_TRACE(std::string(c.src) + " -> " + c.dst);
        const Mat3 m = bradfordAdaptation(findIlluminant(c.src)->xy, findIlluminant(c.dst)->xy);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j) EXPECT_NEAR(m.m[i][j], c.m[i][j], 5e-4);
    }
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
    const auto res = Converter(preset("Wide Gamut"), preset("sRGB")).convert(randomImage(40, 30, 3));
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
