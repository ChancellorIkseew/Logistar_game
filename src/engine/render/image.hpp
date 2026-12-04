#pragma once
#include <cstdint>
#include <vector>

struct Image {
    int width = 0;
    int height = 0;
    int channels = 4;       // 1=gray, 2=gray+alpha, 3=RGB, 4=RGBA
    std::vector<uint8_t> data;

    constexpr Image() = default;
    constexpr Image(int w, int h, int channels = 4)
        : width(w), height(h), channels(channels),
        data(size_t(w) * size_t(h) * size_t(channels), 0) {
    }
    constexpr Image(int w, int h, int channels, std::vector<uint8_t>&& data)
        : width(w), height(h), channels(channels), data(std::move(data)) {}

    constexpr bool valid() const noexcept {
        return width > 0 && height > 0 && channels > 0 &&
            data.size() == size_t(width) * size_t(height) * size_t(channels);
    }

    constexpr bool hasPixel(int x, int y) const noexcept {
        return x >= 0 && x < width && y >= 0 && y < height && Image::valid();
    }

    constexpr void setPixel(int x, int y, uint32_t color) noexcept {
        const size_t start = (size_t(x) + size_t(y) * width) * size_t(channels);
        const uint8_t r = uint8_t((color >> 24) & 0xFF);
        const uint8_t g = uint8_t((color >> 16) & 0xFF);
        const uint8_t b = uint8_t((color >> 8) & 0xFF);
        const uint8_t a = uint8_t(color & 0xFF);
        switch (channels) {
        case 1:
            data[start] = r;
            break;
        case 2:
            data[start] = r; data[start + 1] = a;
            break;
        case 3:
            data[start] = r; data[start + 1] = g; data[start + 2] = b;
            break;
        case 4:
            data[start] = r; data[start + 1] = g;
            data[start + 2] = b; data[start + 3] = a;
            break;
        default:
            break;
        }
    }
};
