#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace color {

// 8-bit RGB image, interleaved, 3 bytes per pixel, no row padding.
struct ImageBuffer {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> data;

    ImageBuffer() = default;
    ImageBuffer(int w, int h)
        : width(w), height(h), data(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3, 0) {}

    std::size_t pixelCount() const {
        return static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    }
    bool empty() const { return data.empty(); }

    // Pointer to the 3 bytes (R, G, B) of pixel (x, y).
    std::uint8_t* pixel(int x, int y) { return data.data() + pixelIndex(x, y) * 3; }
    const std::uint8_t* pixel(int x, int y) const { return data.data() + pixelIndex(x, y) * 3; }

private:
    std::size_t pixelIndex(int x, int y) const {
        return static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x);
    }
};

}  // namespace color
