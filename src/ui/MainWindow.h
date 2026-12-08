#pragma once

#include <QColor>
#include <QImage>
#include <QMainWindow>

#include "color/Converter.h"

class ConversionController;
class ImageView;
class ProfileEditor;
class HelpWindow;
class QAction;
class QLabel;
class QPushButton;
class QRadioButton;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Loads an image file (RGB888, EXIF orientation applied). Returns false and shows a message on failure.
    bool loadImage(const QString& path);
    // Writes the result image to path (format by extension). Tags it with the target profile when embedding
    // is on; pixel values are never changed. Returns false and shows a message on failure.
    bool saveResultTo(const QString& path);
    // "Embed target profile on save" option (on by default).
    void setEmbedTargetProfile(bool embed);
    bool embedTargetProfile() const;
    // Image shown in the right view (the converted result to save); null if none yet.
    QImage resultImage() const;

    // Out-of-gamut preview mode; keeps the radio buttons and the View menu in sync.
    void setGamutMode(color::GamutMode mode);
    color::GamutMode gamutMode() const;
    void setHighlightColor(const QColor& color);

    ConversionController* conversionController() const { return m_controller; }

    // "12 345 px (4.2 %)"
    static QString formatOutOfGamut(qsizetype count, qsizetype total);

private slots:
    void openImage();
    void saveResult();
    void chooseHighlightColor();
    void showHelp();
    void showAbout();
    void onResultReady(const QImage& image, qsizetype outOfGamut, qsizetype total);

private:
    void createMenus();
    QWidget* createGamutPanel();
    void updateActions();
    void updateStatus();
    void updateColorButton();

    ProfileEditor* m_source = nullptr;
    ProfileEditor* m_target = nullptr;
    ImageView* m_original = nullptr;
    ImageView* m_converted = nullptr;
    ConversionController* m_controller = nullptr;

    QAction* m_saveAction = nullptr;
    QAction* m_embedAction = nullptr;
    QAction* m_highlightAction = nullptr;
    QAction* m_approximateAction = nullptr;
    QRadioButton* m_highlightRadio = nullptr;
    QRadioButton* m_approximateRadio = nullptr;
    QPushButton* m_colorButton = nullptr;
    QLabel* m_gamutLabel = nullptr;

    QString m_fileName;
    HelpWindow* m_help = nullptr;
    bool m_sourceFromEmbedded = false;
};
