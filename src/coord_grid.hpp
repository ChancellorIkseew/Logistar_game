#pragma once
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"
#include "player/camera.hpp"

inline void drawCoordGrid(Renderer& renderer, const Camera& camera) {
    using FP = FloatPoint;
    constexpr std::string_view NUMBERS[20] = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" ,
    "10", "11", "12", "13", "14", "15", "16", "17", "18", "19" };
    constexpr uint32_t GRID_COLOR = 0xFF'FF'FF'FF;
    constexpr FloatPoint GLIPH_SIZE(8, 16);
    const float scale = camera.getMapScale();
    auto toScreen = [&camera](int x, int y) noexcept { return mh::floor(camera.fromMapToScreen(FloatPoint(x, y))); };

    for (int i = 1; i < 20; ++i) {
        renderer.drawRect(toScreen(-1000 + 100 * i, -1000), FP(1.f, 2000.f * scale), FP(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 1; i < 20; ++i) {
        renderer.drawRect(toScreen(-1000, -1000 + 100 * i), FP(2000.f * scale, 1.f), FP(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 0; i < 20; ++i) {
        text::drawGlyph(renderer, U'A' + i, toScreen(-950 + 100 * i, -1000) - GLIPH_SIZE * 0.5f, GRID_COLOR);
    }

    for (int i = 0; i < 20; ++i) {
        text::drawString(renderer, NUMBERS[i], toScreen(-1000, -950 + 100 * i) - GLIPH_SIZE * 0.5f, GRID_COLOR);
    }
}
