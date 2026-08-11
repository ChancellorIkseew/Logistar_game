#pragma once
#include <format>
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"
#include "player/camera.hpp"

inline void drawGrid(Renderer& renderer, const Camera& camera) {
    constexpr uint32_t GRID_COLOR = 0xFF'FF'FF'FF;
    constexpr PixelCoord GLIPH_SIZE(8, 16);
    const float scale = camera.getMapScale();
    auto toScreen = [&camera](int x, int y) noexcept { return t1::floor(camera.fromMapToScreen(PixelCoord(x, y))); };

    for (int i = 1; i < 20; ++i) {
        renderer.drawRect(toScreen(-1000 + 100 * i, -1000), PixelCoord(1.f, 2000.f * scale), PixelCoord(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 1; i < 20; ++i) {
        renderer.drawRect(toScreen(-1000, -1000 + 100 * i), PixelCoord(2000.f * scale, 1.f), PixelCoord(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 0; i < 20; ++i) {
        text::drawGlyph(renderer, U'A' + i, toScreen(-950 + 100 * i, -1000) - GLIPH_SIZE / 2, GRID_COLOR);
    }

    for (int i = 0; i < 20; ++i) {
        text::drawString(renderer, std::format("{}", i), toScreen(-1000, -950 + 100 * i) - GLIPH_SIZE / 2, GRID_COLOR);
    }
}
