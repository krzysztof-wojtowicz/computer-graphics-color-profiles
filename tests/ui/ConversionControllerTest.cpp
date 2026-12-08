#include <QCoreApplication>
#include <QImage>
#include <QSignalSpy>
#include <QTest>

#include <gtest/gtest.h>

#include <memory>

#include "TestImage.h"
#include "color/Converter.h"
#include "color/Presets.h"
#include "ui/ConversionController.h"

namespace {

QImage expectedImage(const QImage& src, const color::ColorProfile& s, const color::ColorProfile& t,
                     color::GamutMode mode, std::size_t* count = nullptr) {
    const color::Converter conv(s, t, mode);
    const color::ConversionResult r = conv.convert(ConversionController::toBuffer(src));
    if (count) *count = r.outOfGamutCount;
    return ConversionController::toQImage(r.image);
}

}  // namespace

TEST(ConversionControllerTest, BufferRoundTripHandlesRowPadding) {
    const QImage img = makeTestImage();
    ASSERT_NE(img.bytesPerLine(), img.width() * 3);
    const color::ImageBuffer buf = ConversionController::toBuffer(img);
    EXPECT_EQ(buf.width, img.width());
    EXPECT_EQ(buf.height, img.height());
    const QColor c = img.pixelColor(5, 7);
    const std::uint8_t* px = buf.pixel(5, 7);
    EXPECT_EQ(px[0], c.red());
    EXPECT_EQ(px[1], c.green());
    EXPECT_EQ(px[2], c.blue());
    EXPECT_EQ(ConversionController::toQImage(buf), img);
}

TEST(ConversionControllerTest, ResultMatchesConverter) {
    ConversionController c;
    QSignalSpy spy(&c, &ConversionController::resultReady);
    const auto wide = *color::findPreset("Wide Gamut");
    const auto srgb = *color::findPreset("sRGB");
    const QImage img = makeTestImage();
    c.setSourceProfile(wide);
    c.setTargetProfile(srgb);
    c.setImage(img);
    c.waitForFinished();
    ASSERT_EQ(spy.count(), 1);
    EXPECT_FALSE(c.isBusy());

    std::size_t count = 0;
    EXPECT_EQ(c.result(), expectedImage(img, wide, srgb, color::GamutMode::Highlight, &count));
    EXPECT_GT(count, 0u);
    EXPECT_EQ(c.outOfGamutCount(), static_cast<qsizetype>(count));
    EXPECT_EQ(c.totalPixels(), qsizetype(img.width()) * img.height());
    EXPECT_EQ(spy.at(0).at(1).value<qsizetype>(), static_cast<qsizetype>(count));
}

TEST(ConversionControllerTest, StaleRequestsAreDropped) {
    ConversionController c;
    QSignalSpy spy(&c, &ConversionController::resultReady);
    const QImage img = makeTestImage(400, 300);
    c.setImage(img);
    for (const auto& p : color::presetProfiles()) c.setTargetProfile(p);
    c.setSourceProfile(*color::findPreset("Wide Gamut"));
    const auto lastTarget = *color::findPreset("Apple RGB");
    c.setTargetProfile(lastTarget);

    // Let every run finish and every queued finished-notification arrive.
    for (int i = 0; i < 100 && spy.count() == 0; ++i) QTest::qWait(100);
    QTest::qWait(200);
    ASSERT_EQ(spy.count(), 1);
    EXPECT_EQ(c.result(),
              expectedImage(img, *color::findPreset("Wide Gamut"), lastTarget, color::GamutMode::Highlight));
}

TEST(ConversionControllerTest, ModeAndHighlightColorRestartConversion) {
    ConversionController c;
    c.setSourceProfile(*color::findPreset("Wide Gamut"));
    c.setImage(makeTestImage());
    c.waitForFinished();
    const QImage highlighted = c.result();
    c.setHighlightColor(Qt::black);
    c.waitForFinished();
    EXPECT_NE(c.result(), highlighted);
    c.setMode(color::GamutMode::Approximate);
    EXPECT_TRUE(c.isBusy());
    c.waitForFinished();
    EXPECT_EQ(c.result(), expectedImage(makeTestImage(), *color::findPreset("Wide Gamut"),
                                        *color::findPreset("sRGB"), color::GamutMode::Approximate));
}

TEST(ConversionControllerTest, NullImageClearsResult) {
    ConversionController c;
    QSignalSpy cleared(&c, &ConversionController::resultCleared);
    c.setImage(makeTestImage());
    c.waitForFinished();
    EXPECT_FALSE(c.result().isNull());
    c.setImage(QImage());
    EXPECT_EQ(cleared.count(), 1);
    EXPECT_TRUE(c.result().isNull());
    EXPECT_FALSE(c.isBusy());
}

TEST(ConversionControllerTest, DestroyWhileRunningIsSafe) {
    for (int i = 0; i < 5; ++i) {
        auto c = std::make_unique<ConversionController>();
        c->setImage(makeTestImage(1500, 1000));
        c->setTargetProfile(*color::findPreset("Wide Gamut"));
        c.reset();
    }
    QTest::qWait(50);  // pending events for the destroyed object must not crash
    SUCCEED();
}
