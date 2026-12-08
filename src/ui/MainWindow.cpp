#include "ui/MainWindow.h"

#include <QAction>
#include <QActionGroup>
#include <QColorDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QGridLayout>
#include <QGroupBox>
#include <QImageReader>
#include <QImageWriter>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>

#include "color/Presets.h"
#include "ui/ChromaticityDiagram.h"
#include "ui/ColorSpaceMapping.h"
#include "ui/ConversionController.h"
#include "ui/HelpWindow.h"
#include "ui/ImageView.h"
#include "ui/ProfileEditor.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle(tr("Color Profiles"));

    m_controller = new ConversionController(this);
    m_controller->setObjectName("conversionController");

    m_source = new ProfileEditor(tr("Source profile"));
    m_source->setObjectName("sourceEditor");
    m_target = new ProfileEditor(tr("Target profile"));
    m_target->setObjectName("targetEditor");
    m_source->setProfile(*color::findPreset("sRGB"));
    m_target->setProfile(*color::findPreset("Wide Gamut"));
    m_controller->setSourceProfile(m_source->profile());
    m_controller->setTargetProfile(m_target->profile());
    // Each change restarts the conversion: Save result stays disabled until the new result arrives.
    connect(m_source, &ProfileEditor::profileChanged, this, [this](const color::ColorProfile& p) {
        m_controller->setSourceProfile(p);
        updateActions();
    });
    connect(m_target, &ProfileEditor::profileChanged, this, [this](const color::ColorProfile& p) {
        m_controller->setTargetProfile(p);
        updateActions();
    });
    connect(m_controller, &ConversionController::resultReady, this, &MainWindow::onResultReady);
    connect(m_controller, &ConversionController::resultCleared, this, [this] {
        m_converted->setImage(QImage());
        m_converted->setPlaceholder(tr("Conversion failed"));
        m_gamutLabel->setText(tr("—"));
        updateStatus();
        updateActions();
    });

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

    // Right column: the chromaticity diagram above the out-of-gamut panel.
    auto* right = new QWidget;
    right->setObjectName("rightColumn");
    auto* rightLayout = new QVBoxLayout(right);
    auto* diagram = new ChromaticityDiagram;
    diagram->setObjectName("chromaticityDiagram");
    diagram->setSourceProfile(m_source->profile());
    diagram->setTargetProfile(m_target->profile());
    connect(m_source, &ProfileEditor::profileChanged, diagram, &ChromaticityDiagram::setSourceProfile);
    connect(m_target, &ProfileEditor::profileChanged, diagram, &ChromaticityDiagram::setTargetProfile);
    rightLayout->addWidget(diagram, 1);
    rightLayout->addWidget(createGamutPanel());

    auto* splitter = new QSplitter(Qt::Horizontal);
    splitter->setObjectName("mainSplitter");
    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    setCentralWidget(splitter);

    createMenus();
    statusBar()->showMessage(tr("No image loaded"));
    updateActions();
    resize(1100, 700);
}

QWidget* MainWindow::createGamutPanel() {
    auto* box = new QGroupBox(tr("Out of gamut"));
    box->setObjectName("gamutPanel");
    auto* layout = new QGridLayout(box);

    m_highlightRadio = new QRadioButton(tr("Highlight"));
    m_highlightRadio->setObjectName("highlightRadio");
    m_highlightRadio->setChecked(true);
    m_approximateRadio = new QRadioButton(tr("Approximate"));
    m_approximateRadio->setObjectName("approximateRadio");
    m_colorButton = new QPushButton;
    m_colorButton->setObjectName("highlightColorButton");
    m_colorButton->setToolTip(tr("Highlight color"));
    m_gamutLabel = new QLabel(tr("—"));
    m_gamutLabel->setObjectName("outOfGamutLabel");

    layout->addWidget(m_highlightRadio, 0, 0);
    layout->addWidget(m_colorButton, 0, 1);
    layout->addWidget(m_approximateRadio, 1, 0, 1, 2);
    layout->addWidget(m_gamutLabel, 2, 0, 1, 2);
    layout->setColumnStretch(2, 1);

    connect(m_highlightRadio, &QRadioButton::toggled, this, [this](bool on) {
        if (on) setGamutMode(color::GamutMode::Highlight);
    });
    connect(m_approximateRadio, &QRadioButton::toggled, this, [this](bool on) {
        if (on) setGamutMode(color::GamutMode::Approximate);
    });
    connect(m_colorButton, &QPushButton::clicked, this, &MainWindow::chooseHighlightColor);
    updateColorButton();
    return box;
}

void MainWindow::createMenus() {
    QMenu* file = menuBar()->addMenu(tr("&File"));
    QAction* open = file->addAction(tr("&Open image…"), this, &MainWindow::openImage);
    open->setShortcut(QKeySequence::Open);
    open->setObjectName("openAction");
    m_saveAction = file->addAction(tr("&Save result…"), this, &MainWindow::saveResult);
    m_saveAction->setShortcut(QKeySequence::Save);
    m_saveAction->setObjectName("saveAction");
    m_embedAction = file->addAction(tr("&Embed target profile on save"));
    m_embedAction->setCheckable(true);
    m_embedAction->setChecked(true);
    m_embedAction->setObjectName("embedProfileAction");
    file->addSeparator();
    QAction* quit = file->addAction(tr("&Quit"), this, &QWidget::close);
    quit->setShortcut(QKeySequence::Quit);

    QMenu* view = menuBar()->addMenu(tr("&View"));
    QMenu* gamut = view->addMenu(tr("Out of &gamut"));
    auto* group = new QActionGroup(this);
    group->setExclusive(true);
    m_highlightAction = gamut->addAction(tr("&Highlight"));
    m_highlightAction->setObjectName("highlightAction");
    m_approximateAction = gamut->addAction(tr("&Approximate"));
    m_approximateAction->setObjectName("approximateAction");
    for (QAction* a : {m_highlightAction, m_approximateAction}) {
        a->setCheckable(true);
        group->addAction(a);
    }
    m_highlightAction->setChecked(true);
    m_highlightAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_1));
    m_approximateAction->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_2));
    QAction* toggle = view->addAction(tr("&Toggle out-of-gamut mode"));
    toggle->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_G));
    toggle->setObjectName("toggleModeAction");
    connect(toggle, &QAction::triggered, this, [this] {
        setGamutMode(gamutMode() == color::GamutMode::Highlight ? color::GamutMode::Approximate
                                                                : color::GamutMode::Highlight);
    });
    QMenu* help = menuBar()->addMenu(tr("&Help"));
    QAction* helpAction = help->addAction(tr("&Help"), this, &MainWindow::showHelp);
    helpAction->setShortcut(QKeySequence::HelpContents);
    helpAction->setObjectName("helpAction");
    QAction* about = help->addAction(tr("&About"), this, &MainWindow::showAbout);
    about->setObjectName("aboutAction");
    about->setMenuRole(QAction::NoRole);

    connect(m_highlightAction, &QAction::triggered, this, [this] { setGamutMode(color::GamutMode::Highlight); });
    connect(m_approximateAction, &QAction::triggered, this,
            [this] { setGamutMode(color::GamutMode::Approximate); });
}

void MainWindow::showHelp() {
    if (!m_help) m_help = new HelpWindow(this);
    m_help->show();
    m_help->raise();
    m_help->activateWindow();
}

void MainWindow::showAbout() {
    QMessageBox::about(this, tr("About Color Profiles"),
                       tr("<b>Color Profiles</b><br>An image shown as-is and converted between a source and a "
                          "target RGB color profile, with an out-of-gamut preview and the CIE xy chromaticity "
                          "diagram.<br>Qt 6, C++20."));
}

void MainWindow::setGamutMode(color::GamutMode mode) {
    const bool highlight = mode == color::GamutMode::Highlight;
    {
        const QSignalBlocker b1(m_highlightRadio), b2(m_approximateRadio);
        (highlight ? m_highlightRadio : m_approximateRadio)->setChecked(true);
        (highlight ? m_highlightAction : m_approximateAction)->setChecked(true);
    }
    m_controller->setMode(mode);
    updateActions();
}

color::GamutMode MainWindow::gamutMode() const {
    return m_controller->mode();
}

void MainWindow::setHighlightColor(const QColor& color) {
    m_controller->setHighlightColor(color);
    updateColorButton();
    updateActions();
}

void MainWindow::chooseHighlightColor() {
    const QColor c = QColorDialog::getColor(m_controller->highlightColor(), this, tr("Highlight color"));
    if (c.isValid()) setHighlightColor(c);
}

void MainWindow::updateColorButton() {
    QPixmap swatch(16, 16);
    swatch.fill(m_controller->highlightColor());
    m_colorButton->setIcon(QIcon(swatch));
}

QString MainWindow::formatOutOfGamut(qsizetype count, qsizetype total) {
    // Digits grouped by spaces regardless of the locale, e.g. "12 345".
    QString digits = QString::number(count);
    for (qsizetype i = digits.size() - 3; i > 0; i -= 3) digits.insert(i, QLatin1Char(' '));
    const double percent = total > 0 ? 100.0 * static_cast<double>(count) / static_cast<double>(total) : 0.0;
    return tr("%1 px (%2 %)").arg(digits, QString::number(percent, 'f', 1));
}

void MainWindow::onResultReady(const QImage& image, qsizetype outOfGamut, qsizetype total) {
    m_converted->setImage(image);
    m_gamutLabel->setText(formatOutOfGamut(outOfGamut, total));
    updateStatus();
    updateActions();
}

void MainWindow::updateStatus() {
    const QImage& img = m_original->image();
    if (img.isNull()) {
        statusBar()->showMessage(tr("No image loaded"));
        return;
    }
    QString msg = tr("%1 — %2 x %3 px")
                      .arg(m_fileName, QString::number(img.width()), QString::number(img.height()));
    if (!m_controller->isBusy())
        msg += tr(" — out of gamut: %1")
                   .arg(formatOutOfGamut(m_controller->outOfGamutCount(), m_controller->totalPixels()));
    if (m_sourceFromEmbedded) msg += tr(" — source from embedded ICC");
    statusBar()->showMessage(msg);
}

void MainWindow::updateActions() {
    m_saveAction->setEnabled(!resultImage().isNull() && !m_controller->isBusy());
    m_colorButton->setEnabled(m_controller->mode() == color::GamutMode::Highlight);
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
    // The embedded profile only pre-fills the source editor; pixels stay raw and untagged.
    const auto embedded = profileFromColorSpace(img.colorSpace());
    img = img.convertToFormat(QImage::Format_RGB888);
    img.setColorSpace(QColorSpace());
    m_sourceFromEmbedded = embedded.has_value();
    if (embedded) m_source->setProfile(*embedded);
    m_fileName = QFileInfo(path).fileName();
    m_original->setImage(img);
    m_converted->setImage(QImage());
    m_converted->setPlaceholder(tr("Converting…"));
    m_gamutLabel->setText(tr("—"));
    m_controller->setImage(img);
    updateStatus();
    updateActions();
    return true;
}

void MainWindow::openImage() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Open image"), QString(),
                                                      tr("Images (*.png *.jpg *.jpeg *.bmp);;All files (*)"));
    if (!path.isEmpty()) loadImage(path);
}

void MainWindow::setEmbedTargetProfile(bool embed) {
    m_embedAction->setChecked(embed);
}

bool MainWindow::embedTargetProfile() const {
    return m_embedAction->isChecked();
}

bool MainWindow::saveResultTo(const QString& path) {
    QImage img = resultImage();
    if (img.isNull()) return false;
    // setColorSpace only tags the image (no pixel conversion); PNG and JPEG writers store it as ICC.
    if (embedTargetProfile()) img.setColorSpace(colorSpaceFromProfile(m_target->profile()));
    QImageWriter writer(path);
    if (!writer.write(img)) {
        QMessageBox::warning(this, tr("Save result"), tr("Cannot write %1:\n%2").arg(path, writer.errorString()));
        return false;
    }
    return true;
}

void MainWindow::saveResult() {
    if (resultImage().isNull()) {
        QMessageBox::information(this, tr("Save result"), tr("There is no result to save."));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("Save result"), QString(),
                                                      tr("PNG (*.png);;JPEG (*.jpg *.jpeg)"));
    if (!path.isEmpty()) saveResultTo(path);
}
