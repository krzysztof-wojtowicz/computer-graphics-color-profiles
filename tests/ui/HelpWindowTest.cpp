#include <QAction>
#include <QFile>
#include <QTextBrowser>

#include <gtest/gtest.h>

#include "ui/HelpWindow.h"
#include "ui/MainWindow.h"

TEST(HelpWindowTest, ResourcesExistForBothLanguages) {
    for (HelpLanguage lang : {HelpLanguage::English, HelpLanguage::Polish}) {
        QFile f(HelpWindow::helpPath(lang));
        ASSERT_TRUE(f.open(QIODevice::ReadOnly)) << f.fileName().toStdString();
        EXPECT_GT(f.size(), 500);
    }
}

TEST(HelpWindowTest, DefaultsToEnglishAndSwitchesToPolish) {
    HelpWindow w;
    auto* browser = w.findChild<QTextBrowser*>("helpBrowser");
    ASSERT_NE(browser, nullptr);
    EXPECT_EQ(w.language(), HelpLanguage::English);
    EXPECT_TRUE(browser->toPlainText().contains("What the app does"));
    w.setLanguage(HelpLanguage::Polish);
    EXPECT_TRUE(browser->toPlainText().contains("Do czego służy aplikacja"));
    EXPECT_FALSE(browser->toPlainText().contains("What the app does"));
}

TEST(HelpWindowTest, MainWindowHelpActionOpensNonModalWindow) {
    MainWindow w;
    auto* action = w.findChild<QAction*>("helpAction");
    ASSERT_NE(action, nullptr);
    EXPECT_EQ(action->shortcut(), QKeySequence(QKeySequence::HelpContents));
    EXPECT_NE(w.findChild<QAction*>("aboutAction"), nullptr);
    EXPECT_EQ(w.findChild<HelpWindow*>("helpWindow"), nullptr);
    action->trigger();
    auto* help = w.findChild<HelpWindow*>("helpWindow");
    ASSERT_NE(help, nullptr);
    EXPECT_TRUE(help->isVisible());
    EXPECT_FALSE(help->isModal());
}
