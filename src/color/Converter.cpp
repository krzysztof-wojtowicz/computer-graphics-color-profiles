#include "color/Converter.h"

#include <algorithm>
#include <cmath>

#include "color/ChromaticAdaptation.h"
#include "color/GamutCheck.h"
#include "color/Gamma.h"

namespace color {

namespace {

std::uint8_t encode8(double linear, double gamma) {
    const double e = gammaEncode(std::clamp(linear, 0.0, 1.0), gamma);
    return static_cast<std::uint8_t>(std::lround(std::clamp(e, 0.0, 1.0) * 255.0));
}

}  // namespace

Converter::Converter(const ColorProfile& source, const ColorProfile& target, GamutMode mode, Rgb8 highlight)
    : matrix_(target.xyzToRgb() * bradfordAdaptation(source.white, target.white) * source.rgbToXyz()),
      targetGamma_(target.gamma),
      mode_(mode),
      highlight_(highlight) {
    for (int i = 0; i < 256; ++i)
        decodeLut_[static_cast<std::size_t>(i)] = static_cast<float>(gammaDecode(i / 255.0, source.gamma));
}

ConversionResult Converter::prepareResult(const ImageBuffer& src) {
    ConversionResult r;
    r.image = ImageBuffer(src.width, src.height);
    r.outOfGamut.assign(src.pixelCount(), 0);
    return r;
}

std::size_t Converter::convertRows(const ImageBuffer& src, int rowBegin, int rowEnd,
                                   ConversionResult& result) const {
    rowBegin = std::max(rowBegin, 0);
    rowEnd = std::min(rowEnd, src.height);
    const std::size_t w = static_cast<std::size_t>(src.width);
    std::size_t count = 0;

    for (int y = rowBegin; y < rowEnd; ++y) {
        const std::size_t first = static_cast<std::size_t>(y) * w;
        for (std::size_t i = first; i < first + w; ++i) {
            const std::uint8_t* in = &src.data[i * 3];
            const Vec3 lin{decodeLut_[in[0]], decodeLut_[in[1]], decodeLut_[in[2]]};
            const Vec3 out = matrix_ * lin;
            std::uint8_t* px = &result.image.data[i * 3];

            const bool outside = !isInGamut(out);
            if (outside) {
                result.outOfGamut[i] = 1;
                ++count;
            } else {
                result.outOfGamut[i] = 0;
            }

            if (outside && mode_ == GamutMode::Highlight) {
                px[0] = highlight_.r;
                px[1] = highlight_.g;
                px[2] = highlight_.b;
            } else {
                const Vec3 c = clip(out);
                px[0] = encode8(c.x, targetGamma_);
                px[1] = encode8(c.y, targetGamma_);
                px[2] = encode8(c.z, targetGamma_);
            }
        }
    }
    return count;
}

ConversionResult Converter::convert(const ImageBuffer& src) const {
    ConversionResult r = prepareResult(src);
    r.outOfGamutCount = convertRows(src, 0, src.height, r);
    return r;
}

}  // namespace color
