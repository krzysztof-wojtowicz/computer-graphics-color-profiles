#include <gtest/gtest.h>

#include "color/Presets.h"

using namespace color;

TEST(PresetsTest, AllProfilesPresentWithUniqueNames) {
    const auto& list = presetProfiles();
    EXPECT_EQ(list.size(), 8u);
    for (size_t i = 0; i < list.size(); ++i)
        for (size_t j = i + 1; j < list.size(); ++j) EXPECT_NE(list[i].name, list[j].name);
}

TEST(PresetsTest, LookupByName) {
    const auto wg = findPreset("Wide Gamut");
    ASSERT_TRUE(wg.has_value());
    EXPECT_DOUBLE_EQ(wg->gamma, 1.2);
    EXPECT_DOUBLE_EQ(wg->white.x, 0.3457);
    EXPECT_DOUBLE_EQ(wg->green.y, 0.8264);
    EXPECT_FALSE(findPreset("nonexistent").has_value());
}

TEST(PresetsTest, Illuminants) {
    EXPECT_EQ(illuminants().size(), 7u);
    const auto d65 = findIlluminant("D65");
    ASSERT_TRUE(d65.has_value());
    EXPECT_DOUBLE_EQ(d65->xy.x, 0.3127);
    EXPECT_DOUBLE_EQ(d65->xy.y, 0.3290);
    EXPECT_FALSE(findIlluminant("Z").has_value());
}
