#pragma once

#include <QImage>
#include <QRectF>
#include <QWidget>

#include "color/ColorProfile.h"

// CIE 1931 xy chromaticity diagram: spectral locus (horseshoe) with the source and target gamuts.
class ChromaticityDiagram : public QWidget {
    Q_OBJECT
public:
    explicit ChromaticityDiagram(QWidget* parent = nullptr);

    void setSourceProfile(const color::ColorProfile& profile);
    void setTargetProfile(const color::ColorProfile& profile);
    const color::ColorProfile& sourceProfile() const { return m_source; }
    const color::ColorProfile& targetProfile() const { return m_target; }

    // Fills the horseshoe with approximate colors (on by default).
    void setColoredFill(bool on);
    bool coloredFill() const { return m_coloredFill; }

    QSize minimumSizeHint() const override { return {280, 330}; }
    QSize sizeHint() const override { return {360, 400}; }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    QRectF plotRect() const;
    QPointF toPixel(double x, double y, const QRectF& plot) const;
    void drawAxes(QPainter& p, const QRectF& plot) const;
    void drawGamut(QPainter& p, const QRectF& plot, const color::ColorProfile& profile, const QColor& color,
                   Qt::PenStyle style) const;
    void drawLegend(QPainter& p, const QRectF& plot) const;
    void updateFillCache(const QRectF& plot);

    color::ColorProfile m_source;
    color::ColorProfile m_target;
    bool m_coloredFill = true;
    QImage m_fill;  // cached horseshoe fill, valid for m_fillSize
    QSize m_fillSize;
};
