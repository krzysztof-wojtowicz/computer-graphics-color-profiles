#include "ui/MainWindow.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QImageReader>
#include <QImageWriter>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QSplitter>
#include <QStatusBar>

#include "color/Presets.h"
#include "ui/ImageView.h"
#include "ui/ProfileEditor.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(tr("Color Profiles"));

    m_source = new ProfileEditor(tr("Source profile"));
    m_source->setObjectName("sourceEditor");
    m_target = new ProfileEditor(tr("Target profile"));
    m_target->setObjectName("targetEditor");
    m_source->setProfile(*color::findPreset("sRGB"));
    m_target->setProfile(*color::findPreset("Wide Gamut"));

    m_original = new ImageView;
    m_original->setObjectName("originalView");
    m_original->setPlaceholder(tr("Open an image (Ctrl+O)"));
    m_converted = new ImageView;
    m_converted->setObjectName("convertedView");

    auto* left = new QWidget;
    auto* grid = new QGridLayout(left);
    grid->addWidget(m_source, 0, 0);
    grid->addWidget(m_target, 0, 1);
    grid->addWidget(new QLabel(tr("Original (no profile)")), 1, 0);
    grid->addWidget(new QLabel(tr("Converted (source → target)")), 1, 1);
    grid->addWidget(m_original, 2, 0);
    grid->addWidget(m_converted, 2, 1);
    grid->setRowStretch(2, 1);

    // The chromaticity diagram / out-of-gamut panel (stages 4-5) will be added as the right column.
    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->setObjectName("mainSplitter");
    splitter->addWidget(left);
    setCentralWidget(splitter);

    createMenus();
    statusBar()->showMessage(tr("No image loaded"));
    updateActions();
    resize(1000, 700);
}

void MainWindow::createMenus() {
    QMenu* file = menuBar()->addMenu(tr("&File"));
    QAction* open = file->addAction(tr("&Open image…"), this, &MainWindow::openImage);
    open->setShortcut(QKeySequence::Open);
    open->setObjectName("openAction");
    m_saveAction = file->addAction(tr("&Save result…"), this, &MainWindow::saveResult);
    m_saveAction->setShortcut(QKeySequence::Save);
    m_saveAction->setObjectName("saveAction");
    file->addSeparator();
    QAction* quit = file->addAction(tr("&Quit"), this, &QWidget::close);
    quit->setShortcut(QKeySequence::Quit);
}

void MainWindow::updateActions() {
    m_saveAction->setEnabled(!resultImage().isNull());
}

QImage MainWindow::resultImage() const {
    return m_converted->image();
}

bool MainWindow::loadImage(const QString& path) {
    QImageReader reader(path);
    reader.setAutoTransform(true);
    QImage img = reader.read();
    if (img.isNull()) {
        QMessageBox::warning(this, tr("Open image"), tr("Cannot read %1:\n%2").arg(path, reader.errorString()));
        return false;
    }
    img = img.convertToFormat(QImage::Format_RGB888);
    m_original->setImage(img);
    // Placeholder until stage 4: the right view shows the unconverted image.
    m_converted->setImage(img);
    statusBar()->showMessage(
        tr("%1 — %2 x %3 px").arg(QFileInfo(path).fileName()).arg(img.width()).arg(img.height()));
    updateActions();
    return true;
}

void MainWindow::openImage() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Open image"), QString(),
                                                      tr("Images (*.png *.jpg *.jpeg *.bmp);;All files (*)"));
    if (!path.isEmpty()) loadImage(path);
}

void MainWindow::saveResult() {
    const QImage img = resultImage();
    if (img.isNull()) {
        QMessageBox::information(this, tr("Save result"), tr("There is no result to save."));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("Save result"), QString(),
                                                      tr("PNG (*.png);;JPEG (*.jpg *.jpeg)"));
    if (path.isEmpty()) return;
    QImageWriter writer(path);
    if (!writer.write(img))
        QMessageBox::warning(this, tr("Save result"), tr("Cannot write %1:\n%2").arg(path, writer.errorString()));
}
