#include <gtest/gtest.h>

#include <string>

#include "color/Presets.h"

using namespace color;

namespace {

void expectXy(const Chromaticity& c, double x, double y) {
    EXPECT_DOUBLE_EQ(c.x, x);
    EXPECT_DOUBLE_EQ(c.y, y);
}

}  // namespace

// Lecture slides 47-51: only the five fully defined color spaces.
TEST(PresetsTest, ProfilesMatchLecture) {
    struct Row {
        const char* name;
        double gamma, wx, wy, rx, ry, gx, gy, bx, by;
    };
    const Row rows[] = {
        {"sRGB", 2.2, 0.31273, 0.32902, 0.64, 0.33, 0.30, 0.60, 0.15, 0.06},
        {"Adobe RGB (1998)", 2.2, 0.31273, 0.32902, 0.64, 0.33, 0.21, 0.71, 0.15, 0.06},
        {"Apple RGB", 1.8, 0.31273, 0.32902, 0.625, 0.34, 0.28, 0.595, 0.155, 0.07},
        {"CIE RGB", 2.2, 1.0 / 3.0, 1.0 / 3.0, 0.735, 0.265, 0.274, 0.717, 0.167, 0.007},
        {"Wide Gamut", 1.2, 0.34567, 0.35850, 0.7347, 0.2653, 0.1152, 0.8264, 0.1566, 0.0177},
    };
    const auto& list = presetProfiles();
    ASSERT_EQ(list.size(), std::size(rows));
    for (std::size_t i = 0; i < list.size(); ++i) {
        const Row& r = rows[i];
        const ColorProfile& p = list[i];
        SCOPED_TRACE(r.name);
        EXPECT_EQ(p.name, r.name);
        EXPECT_DOUBLE_EQ(p.gamma, r.gamma);
        expectXy(p.white, r.wx, r.wy);
        expectXy(p.red, r.rx, r.ry);
        expectXy(p.green, r.gx, r.gy);
        expectXy(p.blue, r.bx, r.by);
    }
}

TEST(PresetsTest, LookupByName) {
    const auto wg = findPreset("Wide Gamut");
    ASSERT_TRUE(wg.has_value());
    EXPECT_DOUBLE_EQ(wg->gamma, 1.2);
    EXPECT_FALSE(findPreset("ProPhoto").has_value());
    EXPECT_FALSE(findPreset("nonexistent").has_value());
}

// Lecture slide 42: illuminant table.
TEST(PresetsTest, IlluminantsMatchLecture) {
    struct Row {
        const char* name;
        double x, y;
    };
    const Row rows[] = {
        {"A", 0.44757, 0.40744},   {"B", 0.34840, 0.35160},   {"C", 0.31006, 0.31615},
        {"D50", 0.34567, 0.35850}, {"D55", 0.33242, 0.34743}, {"D65", 0.31273, 0.32902},
        {"D75", 0.29902, 0.31485}, {"9300K", 0.28480, 0.29320}, {"E", 1.0 / 3.0, 1.0 / 3.0},
        {"F2", 0.37207, 0.37512},  {"F7", 0.31285, 0.32918},  {"F11", 0.38054, 0.37691},
    };
    const auto& list = illuminants();
    ASSERT_EQ(list.size(), std::size(rows));
    for (std::size_t i = 0; i < list.size(); ++i) {
        SCOPED_TRACE(rows[i].name);
        EXPECT_EQ(list[i].name, rows[i].name);
        expectXy(list[i].xy, rows[i].x, rows[i].y);
    }
    EXPECT_FALSE(findIlluminant("Z").has_value());
}
