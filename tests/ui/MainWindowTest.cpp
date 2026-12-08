#include <QImage>
#include <QStatusBar>
#include <QTemporaryDir>

#include <gtest/gtest.h>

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
    EXPECT_FALSE(w.resultImage().isNull());
    EXPECT_TRUE(w.statusBar()->currentMessage().contains("t.png"));
}
