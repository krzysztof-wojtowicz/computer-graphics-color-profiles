#include <QApplication>
#include <QtGlobal>

#include <gtest/gtest.h>

// Widgets need a QApplication; "offscreen" renders without a window system (works in CI).
int main(int argc, char **argv) {
    testing::InitGoogleTest(&argc, argv);
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM"))
        qputenv("QT_QPA_PLATFORM", "offscreen");
    QApplication app(argc, argv);
    return RUN_ALL_TESTS();
}
