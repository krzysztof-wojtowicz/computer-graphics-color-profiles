#include <QAction>
#include <QImage>
#include <QLabel>
#include <QRadioButton>
#include <QStatusBar>
#include <QTemporaryDir>

#include <gtest/gtest.h>

#include "TestImage.h"
#include "color/Converter.h"
#include "color/Presets.h"
#include "ui/ConversionController.h"
#include "ui/ImageView.h"
#include "ui/MainWindow.h"
#include "ui/ProfileEditor.h"

TEST(MainWindowTest, ShowsBothEditorsWithDefaults) {
    MainWindow w;
    w.show();
    auto* src = w.findChild<ProfileEditor*>("sourceEditor");
    auto* dst = w.findChild<ProfileEditor*>("targetEditor");
    ASSERT_NE(src, nullptr);
    ASSERT_NE(dst, nullptr);
    EXPECT_TRUE(src->isVisible());
    EXPECT_TRUE(dst->isVisible());
    EXPECT_EQ(src->profile().name, "sRGB");
    EXPECT_EQ(dst->profile().name, "Wide Gamut");
    EXPECT_EQ(w.windowTitle(), "Color Profiles");
    EXPECT_NE(w.findChild<ImageView*>("originalView"), nullptr);
    EXPECT_NE(w.findChild<ImageView*>("convertedView"), nullptr);
}

TEST(MainWindowTest, LoadImageShowsItAndEnablesSave) {
    MainWindow w;
    EXPECT_TRUE(w.resultImage().isNull());
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.filePath("t.png");
    QImage img(8, 4, QImage::Format_RGB888);
    img.fill(Qt::red);
    ASSERT_TRUE(img.save(path));
    ASSERT_TRUE(w.loadImage(path));
    EXPECT_EQ(w.findChild<ImageView*>("originalView")->image().size(), QSize(8, 4));
    w.conversionController()->waitForFinished();
    EXPECT_FALSE(w.resultImage().isNull());
    EXPECT_TRUE(w.statusBar()->currentMessage().contains("t.png"));
}

namespace {

// Loads the test image through a PNG file and sets Wide Gamut -> sRGB (some pixels out of gamut).
void loadWithProfiles(MainWindow& w, const QImage& img, QTemporaryDir& dir) {
    const QString path = dir.filePath("test.png");
    ASSERT_TRUE(img.save(path));
    ASSERT_TRUE(w.loadImage(path));
    w.findChild<ProfileEditor*>("sourceEditor")->setProfile(*color::findPreset("Wide Gamut"));
    w.findChild<ProfileEditor*>("targetEditor")->setProfile(*color::findPreset("sRGB"));
    w.conversionController()->waitForFinished();
}

color::ConversionResult directConversion(const QImage& img, color::GamutMode mode) {
    const color::Converter conv(*color::findPreset("Wide Gamut"), *color::findPreset("sRGB"), mode);
    return conv.convert(ConversionController::toBuffer(img));
}

}  // namespace

TEST(MainWindowTest, ConvertedViewMatchesConverter) {
    MainWindow w;
    QTemporaryDir dir;
    const QImage img = makeTestImage();
    loadWithProfiles(w, img, dir);
    const auto expected = directConversion(img, color::GamutMode::Highlight);
    EXPECT_EQ(w.resultImage(), ConversionController::toQImage(expected.image));
    EXPECT_EQ(w.findChild<ImageView*>("convertedView")->image(), w.resultImage());
    EXPECT_EQ(w.findChild<ImageView*>("originalView")->image(), img);
}

TEST(MainWindowTest, ToggleModeChangesImageAndSyncsControls) {
    MainWindow w;
    QTemporaryDir dir;
    const QImage img = makeTestImage();
    loadWithProfiles(w, img, dir);
    const QImage highlighted = w.resultImage();

    auto* approxAction = w.findChild<QAction*>("approximateAction");
    auto* approxRadio = w.findChild<QRadioButton*>("approximateRadio");
    auto* highlightRadio = w.findChild<QRadioButton*>("highlightRadio");
    auto* highlightAction = w.findChild<QAction*>("highlightAction");
    ASSERT_TRUE(approxAction && approxRadio && highlightRadio && highlightAction);

    auto* colorButton = w.findChild<QWidget*>("highlightColorButton");
    auto* saveAction = w.findChild<QAction*>("saveAction");
    ASSERT_TRUE(colorButton && saveAction);
    EXPECT_TRUE(colorButton->isEnabled());
    EXPECT_TRUE(saveAction->isEnabled());

    approxAction->trigger();
    EXPECT_TRUE(approxRadio->isChecked());
    EXPECT_FALSE(colorButton->isEnabled());
    EXPECT_FALSE(saveAction->isEnabled());  // busy until the new result arrives
    EXPECT_EQ(w.gamutMode(), color::GamutMode::Approximate);
    w.conversionController()->waitForFinished();
    EXPECT_NE(w.resultImage(), highlighted);
    EXPECT_EQ(w.resultImage(),
              ConversionController::toQImage(directConversion(img, color::GamutMode::Approximate).image));
    EXPECT_TRUE(saveAction->isEnabled());

    highlightRadio->click();
    EXPECT_TRUE(highlightAction->isChecked());
    EXPECT_TRUE(colorButton->isEnabled());
    EXPECT_EQ(w.gamutMode(), color::GamutMode::Highlight);
    w.conversionController()->waitForFinished();
    EXPECT_EQ(w.resultImage(), highlighted);
}

TEST(MainWindowTest, StatisticsMatchMaskCount) {
    MainWindow w;
    QTemporaryDir dir;
    const QImage img = makeTestImage();
    loadWithProfiles(w, img, dir);
    const auto expected = directConversion(img, color::GamutMode::Highlight);
    std::size_t maskCount = 0;
    for (auto m : expected.outOfGamut) maskCount += m;
    ASSERT_GT(maskCount, 0u);
    EXPECT_EQ(expected.outOfGamutCount, maskCount);
    EXPECT_EQ(w.conversionController()->outOfGamutCount(), static_cast<qsizetype>(maskCount));

    const qsizetype total = qsizetype(img.width()) * img.height();
    const QString text = MainWindow::formatOutOfGamut(static_cast<qsizetype>(maskCount), total);
    EXPECT_EQ(w.findChild<QLabel*>("outOfGamutLabel")->text(), text);
    EXPECT_TRUE(w.statusBar()->currentMessage().contains(text));
    EXPECT_TRUE(w.statusBar()->currentMessage().contains("test.png"));
}

TEST(MainWindowTest, FormatOutOfGamut) {
    EXPECT_EQ(MainWindow::formatOutOfGamut(12345, 293929), "12 345 px (4.2 %)");
    EXPECT_EQ(MainWindow::formatOutOfGamut(0, 0), "0 px (0.0 %)");
    EXPECT_EQ(MainWindow::formatOutOfGamut(1234567, 1234567), "1 234 567 px (100.0 %)");
}

TEST(MainWindowTest, HighlightColorIsUsed) {
    MainWindow w;
    QTemporaryDir dir;
    const QImage img = makeTestImage();
    loadWithProfiles(w, img, dir);
    w.setHighlightColor(QColor(0, 255, 0));
    w.conversionController()->waitForFinished();
    const auto expected = directConversion(img, color::GamutMode::Highlight);
    for (int y = 0; y < img.height(); ++y)
        for (int x = 0; x < img.width(); ++x)
            if (expected.outOfGamut[static_cast<std::size_t>(y * img.width() + x)])
                ASSERT_EQ(w.resultImage().pixelColor(x, y), QColor(0, 255, 0));
}
