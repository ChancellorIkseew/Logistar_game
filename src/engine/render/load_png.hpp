#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct PNGImage {
    int width;
    int height;
    int channels; // 1 (gray), 2 (gray+α), 3 (RGB), 4 (RGBA)
    std::vector<uint8_t> data;
};

PNGImage loadPNG(const std::string& blob);
