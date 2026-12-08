#pragma once

#include <QImage>
#include <QString>
#include <QWidget>

// Shows a QImage scaled to fit the widget (aspect ratio kept), or a placeholder text when empty.
class ImageView : public QWidget {
    Q_OBJECT
public:
    explicit ImageView(QWidget* parent = nullptr);

    void setImage(const QImage& image);
    const QImage& image() const { return m_image; }
    void setPlaceholder(const QString& text);

    QSize sizeHint() const override { return {320, 240}; }
    QSize minimumSizeHint() const override { return {64, 64}; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QImage m_image;
    QString m_placeholder;
};
