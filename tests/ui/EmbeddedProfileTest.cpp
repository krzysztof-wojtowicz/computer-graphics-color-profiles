#include <QAction>
#include <QColorSpace>
#include <QImage>
#include <QImageReader>
#include <QImageWriter>
#include <QStatusBar>
#include <QTemporaryDir>

#include <gtest/gtest.h>

#include "TestImage.h"
#include "color/Presets.h"
#include "ui/ColorSpaceMapping.h"
#include "ui/ConversionController.h"
#include "ui/ImageView.h"
#include "ui/MainWindow.h"
#include "ui/ProfileEditor.h"

namespace {

QImage readRaw(const QString& path) {
    QImageReader reader(path);
    return reader.read();
}

// Pixels only: QImage::operator== also compares the color space.
QImage untagged(QImage img) {
    img = img.convertToFormat(QImage::Format_RGB888);
    img.setColorSpace(QColorSpace());
    return img;
}

}  // namespace

TEST(EmbeddedProfileTest, LoadPrefillsSourceFromEmbeddedProfile) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QImage img = makeTestImage();
    QImage tagged = img;
    tagged.setColorSpace(QColorSpace(QColorSpace::AdobeRgb));
    const QString path = dir.filePath("adobe.png");
    ASSERT_TRUE(QImageWriter(path).write(tagged));

    MainWindow w;
    ASSERT_EQ(w.findChild<ProfileEditor*>("sourceEditor")->profile().name, "sRGB");
    ASSERT_TRUE(w.loadImage(path));
    const auto src = w.findChild<ProfileEditor*>("sourceEditor")->profile();
    const auto adobe = *color::findPreset("Adobe RGB (1998)");
    EXPECT_EQ(src.name, adobe.name);
    EXPECT_NEAR(src.green.x, adobe.green.x, 1e-3);
    EXPECT_NEAR(src.gamma, adobe.gamma, 1e-3);
    // Left view: raw pixels, no conversion.
    EXPECT_EQ(w.findChild<ImageView*>("originalView")->image(), img);
    w.conversionController()->waitForFinished();
    EXPECT_TRUE(w.statusBar()->currentMessage().contains("embedded ICC"));
}

TEST(EmbeddedProfileTest, LoadWithoutColorSpaceKeepsSource) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath("plain.png");
    ASSERT_TRUE(makeTestImage().save(path));

    MainWindow w;
    auto* editor = w.findChild<ProfileEditor*>("sourceEditor");
    editor->setProfile(*color::findPreset("Apple RGB"));
    ASSERT_TRUE(w.loadImage(path));
    EXPECT_EQ(editor->profile().name, "Apple RGB");
    w.conversionController()->waitForFinished();
    EXPECT_FALSE(w.statusBar()->currentMessage().contains("embedded ICC"));
}

TEST(EmbeddedProfileTest, SaveEmbedsTargetProfileWithoutChangingPixels) {
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString in = dir.filePath("in.png");
    ASSERT_TRUE(makeTestImage().save(in));

    MainWindow w;
    ASSERT_TRUE(w.embedTargetProfile());
    ASSERT_TRUE(w.loadImage(in));
    w.findChild<ProfileEditor*>("targetEditor")->setProfile(*color::findPreset("Adobe RGB (1998)"));
    w.conversionController()->waitForFinished();
    const QImage result = w.resultImage();
    ASSERT_FALSE(result.isNull());

    const QString out = dir.filePath("out.png");
    ASSERT_TRUE(w.saveResultTo(out));
    const QImage back = readRaw(out);
    ASSERT_TRUE(back.colorSpace().isValid());
    const auto profile = profileFromColorSpace(back.colorSpace());
    ASSERT_TRUE(profile.has_value());
    const auto adobe = *color::findPreset("Adobe RGB (1998)");
    EXPECT_NEAR(profile->green.x, adobe.green.x, 1e-3);
    EXPECT_NEAR(profile->gamma, adobe.gamma, 1e-2);
    EXPECT_EQ(untagged(back), result);
    // The result shown in the app is untouched by tagging.
    EXPECT_FALSE(w.resultImage().colorSpace().isValid());

    w.setEmbedTargetProfile(false);
    const QString plain = dir.filePath("plain.png");
    ASSERT_TRUE(w.saveResultTo(plain));
    EXPECT_FALSE(readRaw(plain).colorSpace().isValid());
    EXPECT_EQ(untagged(readRaw(plain)), result);
}

TEST(EmbeddedProfileTest, MenuHasEmbedActionAndShortcuts) {
    MainWindow w;
    auto* embed = w.findChild<QAction*>("embedProfileAction");
    ASSERT_NE(embed, nullptr);
    EXPECT_TRUE(embed->isCheckable());
    EXPECT_TRUE(embed->isChecked());
    EXPECT_EQ(w.findChild<QAction*>("openAction")->shortcut(), QKeySequence(QKeySequence::Open));
    EXPECT_EQ(w.findChild<QAction*>("saveAction")->shortcut(), QKeySequence(QKeySequence::Save));
    EXPECT_EQ(w.findChild<QAction*>("highlightAction")->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_1));
    EXPECT_EQ(w.findChild<QAction*>("approximateAction")->shortcut(), QKeySequence(Qt::CTRL | Qt::Key_2));
    w.findChild<QAction*>("toggleModeAction")->trigger();
    EXPECT_EQ(w.gamutMode(), color::GamutMode::Approximate);
}
