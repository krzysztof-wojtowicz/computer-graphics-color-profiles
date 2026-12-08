#pragma once

#include <QColor>
#include <QImage>

// Small test image: a horizontal gray/hue gradient plus a row of saturated primaries.
// Odd width so RGB888 rows are padded (bytesPerLine != width * 3).
inline QImage makeTestImage(int width = 37, int height = 23) {
    QImage img(width, height, QImage::Format_RGB888);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const int v = x * 255 / (width - 1);
            const int w = y * 255 / (height - 1);
            img.setPixelColor(x, y, QColor(v, w, 255 - v));
        }
    const QColor saturated[] = {Qt::red, Qt::green, Qt::blue, Qt::cyan, Qt::magenta, Qt::yellow};
    for (int x = 0; x < width; ++x) img.setPixelColor(x, 0, saturated[x % 6]);
    return img;
}
