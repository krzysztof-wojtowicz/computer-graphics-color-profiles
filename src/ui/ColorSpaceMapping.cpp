#include "ui/ColorSpaceMapping.h"

#include <cmath>

#include <QPointF>

#include "color/Presets.h"

namespace {

using Primaries = QColorSpace::Primaries;
using TransferFunction = QColorSpace::TransferFunction;

constexpr double kTolerance = 1e-4;

color::ColorProfile makeProfile(const char* name, color::Chromaticity white, color::Chromaticity r,
                                color::Chromaticity g, color::Chromaticity b) {
    color::ColorProfile p;
    p.name = name;
    p.white = white;
    p.red = r;
    p.green = g;
    p.blue = b;
    return p;
}

// Geometry (white + primaries) of the primaries known to QColorSpace; gamma is filled in separately.
// White points come from the lecture's illuminant table; Qt's 4-digit values are within kTolerance.
std::optional<color::ColorProfile> namedPrimaries(Primaries primaries) {
    const color::Chromaticity d50 = color::findIlluminant("D50")->xy;
    const color::Chromaticity d65 = color::findIlluminant("D65")->xy;
    switch (primaries) {
        case Primaries::SRgb:
            return color::findPreset("sRGB");
        case Primaries::AdobeRgb:
            return color::findPreset("Adobe RGB (1998)");
        case Primaries::ProPhotoRgb:
            // Not a lecture preset, so it stays an embedded-only profile.
            return makeProfile("Embedded: ProPhoto", d50, {0.7347, 0.2653}, {0.1596, 0.8404}, {0.0366, 0.0001});
        case Primaries::DciP3D65:
            return makeProfile("Embedded: DCI-P3", d65, {0.680, 0.320}, {0.265, 0.690},
                               {0.150, 0.060});
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)  // Primaries::Bt2020 was added in Qt 6.8
        case Primaries::Bt2020:
            return makeProfile("Embedded: BT.2020", d65, {0.708, 0.292}, {0.170, 0.797},
                               {0.131, 0.046});
#endif
        case Primaries::Custom:
            break;
    }
    return std::nullopt;
}

bool near(const color::Chromaticity& a, const color::Chromaticity& b) {
    return std::abs(a.x - b.x) < kTolerance && std::abs(a.y - b.y) < kTolerance;
}

bool sameGeometry(const color::ColorProfile& a, const color::ColorProfile& b) {
    return near(a.white, b.white) && near(a.red, b.red) && near(a.green, b.green) && near(a.blue, b.blue);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
color::Chromaticity toChromaticity(const QPointF& p) {
    return {p.x(), p.y()};
}
#endif

std::optional<double> gammaOf(const QColorSpace& cs) {
    switch (cs.transferFunction()) {
        case TransferFunction::Gamma: {
            // ICC fixed-point gammas (e.g. Adobe RGB 2.19921875) are snapped to the common round values.
            const double g = static_cast<double>(cs.gamma());
            for (double common : {1.0, 1.8, 2.2})
                if (std::abs(g - common) < 0.005) return common;
            return g;
        }
        case TransferFunction::SRgb:
            return 2.2;
        case TransferFunction::ProPhotoRgb:
            return 1.8;
        case TransferFunction::Linear:
            return 1.0;
        default:
            return std::nullopt;
    }
}

}  // namespace

std::optional<color::ColorProfile> profileFromColorSpace(const QColorSpace& cs) {
    if (!cs.isValid()) return std::nullopt;
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)  // before 6.8 every valid QColorSpace is RGB
    if (cs.colorModel() != QColorSpace::ColorModel::Rgb) return std::nullopt;
#endif
    const auto gamma = gammaOf(cs);
    if (!gamma || *gamma <= 0.0) return std::nullopt;

    std::optional<color::ColorProfile> profile = namedPrimaries(cs.primaries());
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)  // primaryPoints() and whitePoint() were added in Qt 6.9
    if (!profile) {
        // Qt 6.10 returns primaryPoints() as {red, green, blue, white} although the fields are named
        // white/red/green/blue, so take the white point from whitePoint() and detect the rotated order.
        const QColorSpace::PrimaryPoints pp = cs.primaryPoints();
        const QPointF white = cs.whitePoint();
        QPointF r = pp.redPoint, g = pp.greenPoint, b = pp.bluePoint;
        if (pp.bluePoint == white && pp.whitePoint != white) {
            r = pp.whitePoint;
            g = pp.redPoint;
            b = pp.greenPoint;
        }
        if (white.y() > 0.0 && r.y() > 0.0 && g.y() > 0.0 && b.y() > 0.0)
            profile = makeProfile("Embedded", toChromaticity(white), toChromaticity(r), toChromaticity(g),
                                  toChromaticity(b));
    }
#endif
    if (!profile) return std::nullopt;
    profile->gamma = *gamma;
    return profile;
}

QColorSpace colorSpaceFromProfile(const color::ColorProfile& p) {
    const auto gamma = static_cast<float>(p.gamma);
    for (Primaries named : {Primaries::SRgb, Primaries::AdobeRgb, Primaries::ProPhotoRgb, Primaries::DciP3D65}) {
        const auto geometry = namedPrimaries(named);
        if (geometry && sameGeometry(*geometry, p)) return QColorSpace(named, TransferFunction::Gamma, gamma);
    }
    return QColorSpace(QPointF(p.white.x, p.white.y), QPointF(p.red.x, p.red.y), QPointF(p.green.x, p.green.y),
                       QPointF(p.blue.x, p.blue.y), TransferFunction::Gamma, gamma);
}
