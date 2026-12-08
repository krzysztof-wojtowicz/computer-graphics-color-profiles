#pragma once

#include <QImage>
#include <QMainWindow>

class ImageView;
class ProfileEditor;
class QAction;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

    // Loads an image file (RGB888, EXIF orientation applied). Returns false and shows a message on failure.
    bool loadImage(const QString& path);
    // Image shown in the right view (the result to save); null if none.
    QImage resultImage() const;

private slots:
    void openImage();
    void saveResult();

private:
    void createMenus();
    void updateActions();

    ProfileEditor* m_source = nullptr;
    ProfileEditor* m_target = nullptr;
    ImageView* m_original = nullptr;
    ImageView* m_converted = nullptr;
    QAction* m_saveAction = nullptr;
};
