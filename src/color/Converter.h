#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "color/ColorProfile.h"
#include "color/ImageBuffer.h"
#include "color/Mat3.h"

namespace color {

enum class GamutMode { Highlight, Approximate };

struct Rgb8 {
    std::uint8_t r = 0, g = 0, b = 0;
};

struct ConversionResult {
    ImageBuffer image;
    std::vector<std::uint8_t> outOfGamut;  // one byte per pixel: 1 = out of the target gamut
    std::size_t outOfGamutCount = 0;
};

// Converts 8-bit RGB images from the source profile to the target profile.
// Built once per profile pair; convert*() are const and safe to call from several threads
// on disjoint row ranges.
class Converter {
public:
    Converter(const ColorProfile& source, const ColorProfile& target,
              GamutMode mode = GamutMode::Highlight, Rgb8 highlight = {255, 0, 255});

    // Converts the whole image.
    ConversionResult convert(const ImageBuffer& src) const;

    // Allocates a result sized for src (zeroed, count 0), to be filled with convertRows().
    static ConversionResult prepareResult(const ImageBuffer& src);

    // Converts rows [rowBegin, rowEnd) of src into result (from prepareResult(src)).
    // Returns the number of out-of-gamut pixels in that range; the caller sums them into
    // result.outOfGamutCount (not touched here, so disjoint ranges can run in parallel).
    std::size_t convertRows(const ImageBuffer& src, int rowBegin, int rowEnd, ConversionResult& result) const;

    const Mat3& matrix() const { return matrix_; }

private:
    Mat3 matrix_;
    double targetGamma_;
    GamutMode mode_;
    Rgb8 highlight_;
    std::array<float, 256> decodeLut_{};
};

}  // namespace color
