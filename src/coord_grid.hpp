#pragma once
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"
#include "player/camera.hpp"

inline void drawCoordGrid(Renderer& renderer, const Camera& camera, float mapSize, float chunkSize, int chunksPerLine) {
    using FP = FloatPoint;
    constexpr std::string_view NUMBERS[25] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9",
    "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21", "22", "23", "24"};
    constexpr uint32_t GRID_COLOR = 0xFF'FF'FF'FF;
    constexpr FloatPoint GLIPH_SIZE(8, 16);
    const float scale = camera.getMapScale();
    auto toScreen = [&camera](int x, int y) noexcept { return mh::floor(camera.fromMapToScreen(FloatPoint(x, y))); };

    for (int i = 1; i < chunksPerLine; ++i) {
        renderer.drawRect(toScreen(0 + chunkSize * i, 0), FP(1.f, mapSize * scale), FP(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 1; i < chunksPerLine; ++i) {
        renderer.drawRect(toScreen(0, 0 + chunkSize * i), FP(mapSize * scale, 1.f), FP(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 0; i < chunksPerLine; ++i) {
        text::drawGlyph(renderer, U'A' + i, toScreen(chunkSize / 2.f + chunkSize * i, 0) - GLIPH_SIZE * 0.5f, GRID_COLOR);
    }

    for (int i = 0; i < chunksPerLine; ++i) {
        text::drawString(renderer, NUMBERS[i], toScreen(0, chunkSize / 2.f + chunkSize * i) - GLIPH_SIZE * 0.5f, GRID_COLOR);
    }
}
