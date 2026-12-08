#include "ui/ChromaticityDiagram.h"

#include <algorithm>
#include <cmath>

#include <QPainter>
#include <QPolygonF>

#include "color/SpectralLocus.h"

namespace {

constexpr double kXMax = 0.8;
constexpr double kYMax = 0.9;
constexpr double kMarginLeft = 38;
constexpr double kMarginRight = 12;
constexpr double kMarginTop = 12;
constexpr double kMarginBottom = 80;  // tick labels + legend

const QColor kSourceColor(20, 20, 20);
const QColor kTargetColor(255, 255, 255);
const QColor kTargetOutline(40, 40, 40);

// Approximate display color of a chromaticity (Y = 1): linear sRGB, scaled to max channel 1, gamma encoded.
QRgb approximateColor(double x, double y) {
    const double X = x / y;
    const double Z = (1.0 - x - y) / y;
    double r = 3.2406 * X - 1.5372 - 0.4986 * Z;
    double g = -0.9689 * X + 1.8758 + 0.0415 * Z;
    double b = 0.0557 * X - 0.2040 + 1.0570 * Z;
    r = std::max(r, 0.0);
    g = std::max(g, 0.0);
    b = std::max(b, 0.0);
    const double m = std::max({r, g, b, 1e-9});
    auto enc = [m](double v) {
        v /= m;
        v = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
        return std::clamp(static_cast<int>(std::lround(v * 255.0)), 0, 255);
    };
    return qRgb(enc(r), enc(g), enc(b));
}

QPolygonF locusPolygon() {
    QPolygonF poly;
    for (const auto& pt : color::spectralLocus()) poly << QPointF(pt.x, pt.y);
    return poly;  // closed implicitly by the purple line (700 nm -> 380 nm)
}

}  // namespace

ChromaticityDiagram::ChromaticityDiagram(QWidget* parent) : QWidget(parent) {
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void ChromaticityDiagram::setSourceProfile(const color::ColorProfile& profile) {
    m_source = profile;
    update();
}

void ChromaticityDiagram::setTargetProfile(const color::ColorProfile& profile) {
    m_target = profile;
    update();
}

void ChromaticityDiagram::setColoredFill(bool on) {
    if (m_coloredFill == on) return;
    m_coloredFill = on;
    update();
}

// Equal scale on both axes: the largest data-aspect rectangle that fits, centered.
QRectF ChromaticityDiagram::plotRect() const {
    const QRectF avail(kMarginLeft, kMarginTop, width() - kMarginLeft - kMarginRight,
                       height() - kMarginTop - kMarginBottom);
    const double s = std::max(1.0, std::min(avail.width() / kXMax, avail.height() / kYMax));
    const QSizeF size(s * kXMax, s * kYMax);
    return QRectF(avail.left() + (avail.width() - size.width()) / 2, avail.top() + (avail.height() - size.height()) / 2,
                  size.width(), size.height());
}

QPointF ChromaticityDiagram::toPixel(double x, double y, const QRectF& plot) const {
    return {plot.left() + x / kXMax * plot.width(), plot.bottom() - y / kYMax * plot.height()};
}

void ChromaticityDiagram::updateFillCache(const QRectF& plot) {
    const QSize size = plot.size().toSize();
    if (size == m_fillSize && !m_fill.isNull()) return;
    m_fillSize = size;
    m_fill = QImage(size, QImage::Format_ARGB32_Premultiplied);
    m_fill.fill(Qt::transparent);
    const QPolygonF poly = locusPolygon();
    for (int py = 0; py < size.height(); ++py) {
        QRgb* line = reinterpret_cast<QRgb*>(m_fill.scanLine(py));
        const double y = (size.height() - py - 0.5) / size.height() * kYMax;
        for (int px = 0; px < size.width(); ++px) {
            const double x = (px + 0.5) / size.width() * kXMax;
            if (y > 0.0 && poly.containsPoint(QPointF(x, y), Qt::OddEvenFill)) line[px] = approximateColor(x, y);
        }
    }
}

void ChromaticityDiagram::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Qt::white);
    const QRectF plot = plotRect();

    // Horseshoe: fill (or light gray) clipped to the plot area.
    QPolygonF horseshoe;
    for (const auto& pt : color::spectralLocus()) horseshoe << toPixel(pt.x, pt.y, plot);
    if (m_coloredFill) {
        updateFillCache(plot);
        p.drawImage(plot.topLeft(), m_fill);
    } else {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(235, 235, 235));
        p.drawPolygon(horseshoe);
    }

    drawAxes(p, plot);

    // Outline: locus curve plus the purple line closing it.
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(60, 60, 60), 1.5));
    p.drawPolygon(horseshoe);

    // Wavelength labels with small ticks.
    QFont small = font();
    small.setPointSizeF(std::max(6.0, font().pointSizeF() - 2));
    p.setFont(small);
    p.setPen(QColor(40, 40, 40));
    for (const auto& pt : color::spectralLocus()) {
        const int nm = pt.wavelengthNm;
        if (nm < 460 || nm > 620 || nm % 20 != 0) continue;
        const QPointF c = toPixel(pt.x, pt.y, plot);
        p.drawEllipse(c, 2.0, 2.0);
        // Label outside the horseshoe: left for blue-green, right for the rest.
        const QString text = QString::number(nm);
        const int w = p.fontMetrics().horizontalAdvance(text);
        if (nm <= 520)
            p.drawText(QPointF(c.x() - w - 5, c.y() + 4), text);
        else
            p.drawText(QPointF(c.x() + 5, c.y() + 4), text);
    }

    drawGamut(p, plot, m_source, kSourceColor, Qt::SolidLine);
    drawGamut(p, plot, m_target, kTargetColor, Qt::DashLine);
    drawLegend(p, plot);
}

void ChromaticityDiagram::drawAxes(QPainter& p, const QRectF& plot) const {
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(0, 0, 0, 40), 1));
    QFont small = font();
    small.setPointSizeF(std::max(6.0, font().pointSizeF() - 1));
    p.setFont(small);
    const QFontMetrics fm(small);

    for (int i = 0; i <= 8; ++i) {  // x: 0.0 .. 0.8
        const double x = i / 10.0;
        const QPointF a = toPixel(x, 0, plot);
        p.setPen(QPen(QColor(0, 0, 0, 40), 1));
        if (i > 0) p.drawLine(a, toPixel(x, kYMax, plot));
        p.setPen(Qt::black);
        p.drawLine(a, a + QPointF(0, 4));
        const QString t = QString::number(x, 'f', 1);
        p.drawText(QPointF(a.x() - fm.horizontalAdvance(t) / 2.0, a.y() + 5 + fm.ascent()), t);
    }
    for (int i = 0; i <= 9; ++i) {  // y: 0.0 .. 0.9
        const double y = i / 10.0;
        const QPointF a = toPixel(0, y, plot);
        p.setPen(QPen(QColor(0, 0, 0, 40), 1));
        if (i > 0) p.drawLine(a, toPixel(kXMax, y, plot));
        p.setPen(Qt::black);
        p.drawLine(a, a - QPointF(4, 0));
        const QString t = QString::number(y, 'f', 1);
        p.drawText(QPointF(a.x() - 6 - fm.horizontalAdvance(t), a.y() + fm.ascent() / 2.0 - 1), t);
    }
    p.setPen(Qt::black);
    p.drawRect(plot);
    p.drawText(QPointF(plot.right() - fm.horizontalAdvance("x") - 2, plot.bottom() + 5 + fm.ascent() + fm.height() - 4),
               "x");
    p.drawText(QPointF(2, plot.top() + fm.ascent()), "y");
}

void ChromaticityDiagram::drawGamut(QPainter& p, const QRectF& plot, const color::ColorProfile& profile,
                                    const QColor& color, Qt::PenStyle style) const {
    QPolygonF tri;
    tri << toPixel(profile.red.x, profile.red.y, plot) << toPixel(profile.green.x, profile.green.y, plot)
        << toPixel(profile.blue.x, profile.blue.y, plot);
    p.setBrush(Qt::NoBrush);
    // Thin contrasting outline under the colored line so it reads over any fill.
    const QColor outline = color.lightness() > 128 ? kTargetOutline : QColor(255, 255, 255);
    p.setPen(QPen(outline, 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolygon(tri);
    p.setPen(QPen(color, 2.0, style, Qt::RoundCap, Qt::RoundJoin));
    p.drawPolygon(tri);

    const QPointF w = toPixel(profile.white.x, profile.white.y, plot);
    p.setPen(QPen(outline, 1.5));
    p.setBrush(color);
    p.drawEllipse(w, 4.0, 4.0);
}

void ChromaticityDiagram::drawLegend(QPainter& p, const QRectF& plot) const {
    const QFontMetrics fm(p.font());
    const QString src = tr("Source: %1").arg(QString::fromStdString(m_source.name));
    const QString dst = tr("Target: %1").arg(QString::fromStdString(m_target.name));
    const int textW = std::max(fm.horizontalAdvance(src), fm.horizontalAdvance(dst));
    const double rowH = fm.height() + 4;
    const double boxW = textW + 44;
    const double boxH = 2 * rowH + 6;
    // Below the plot, under the x axis labels.
    const QRectF box(plot.center().x() - boxW / 2, plot.bottom() + 36, boxW, boxH);
    p.setPen(QPen(QColor(0, 0, 0, 90), 1));
    p.setBrush(QColor(255, 255, 255, 230));
    p.drawRoundedRect(box, 4, 4);

    struct Row {
        QString text;
        QColor color;
        Qt::PenStyle style;
    };
    const Row rows[] = {{src, kSourceColor, Qt::SolidLine}, {dst, kTargetColor, Qt::DashLine}};
    double y = box.top() + 3 + rowH / 2;
    for (const Row& r : rows) {
        const QColor outline = r.color.lightness() > 128 ? kTargetOutline : QColor(255, 255, 255);
        const QPointF a(box.left() + 6, y), b(box.left() + 30, y);
        p.setPen(QPen(outline, 4.0, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(a, b);
        p.setPen(QPen(r.color, 2.0, r.style, Qt::RoundCap));
        p.drawLine(a, b);
        p.setPen(Qt::black);
        p.drawText(QPointF(box.left() + 36, y + fm.ascent() / 2.0 - 1), r.text);
        y += rowH;
    }
}
