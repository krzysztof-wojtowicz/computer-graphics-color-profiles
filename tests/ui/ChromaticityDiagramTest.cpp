#include <QComboBox>
#include <QImage>
#include <QPixmap>

#include <gtest/gtest.h>

#include "color/Presets.h"
#include "ui/ChromaticityDiagram.h"
#include "ui/MainWindow.h"
#include "ui/ProfileEditor.h"

namespace {
bool hasManyColors(const QImage& img) {
    const QRgb first = img.pixel(0, 0);
    int different = 0;
    for (int y = 0; y < img.height(); y += 3)
        for (int x = 0; x < img.width(); x += 3)
            if (img.pixel(x, y) != first) ++different;
    return different > 100;
}
}  // namespace

TEST(ChromaticityDiagramTest, RendersOffscreen) {
    ChromaticityDiagram d;
    d.setSourceProfile(*color::findPreset("sRGB"));
    d.setTargetProfile(*color::findPreset("Wide Gamut"));
    d.resize(400, 440);
    const QPixmap pm = d.grab();
    ASSERT_FALSE(pm.isNull());
    EXPECT_TRUE(hasManyColors(pm.toImage()));

    d.setColoredFill(false);
    EXPECT_FALSE(d.coloredFill());
    EXPECT_TRUE(hasManyColors(d.grab().toImage()));
}

TEST(ChromaticityDiagramTest, StoresProfilesAndRepaintsOnChange) {
    ChromaticityDiagram d;
    d.resize(360, 400);
    d.setSourceProfile(*color::findPreset("sRGB"));
    d.setTargetProfile(*color::findPreset("sRGB"));
    const QImage before = d.grab().toImage();
    d.setTargetProfile(*color::findPreset("Wide Gamut"));
    EXPECT_EQ(d.targetProfile().name, "Wide Gamut");
    EXPECT_EQ(d.sourceProfile().name, "sRGB");
    EXPECT_NE(d.grab().toImage(), before);
}

TEST(ChromaticityDiagramTest, MainWindowDiagramFollowsEditors) {
    MainWindow w;
    w.show();
    auto* d = w.findChild<ChromaticityDiagram*>("chromaticityDiagram");
    ASSERT_NE(d, nullptr);
    EXPECT_EQ(d->sourceProfile().name, "sRGB");
    EXPECT_EQ(d->targetProfile().name, "Wide Gamut");
    auto* src = w.findChild<ProfileEditor*>("sourceEditor");
    auto* dst = w.findChild<ProfileEditor*>("targetEditor");
    src->findChild<QComboBox*>("presetCombo")->setCurrentText("Adobe RGB (1998)");
    EXPECT_EQ(d->sourceProfile().name, "Adobe RGB (1998)");
    auto p = dst->profile();
    p.red.x = 0.7;
    dst->setProfile(p);
    EXPECT_NEAR(d->targetProfile().red.x, 0.7, 1e-9);
}
