#pragma once
#include "engine/math/math.hpp"
#include "engine/render/renderer.hpp"

inline void drawLine(Renderer& renderer, FloatPoint a, FloatPoint b, float thickness, uint32_t color) {
    const FloatPoint delta = b - a;
    const float lenSq = delta.x * delta.x + delta.y * delta.y;
    if (lenSq < 1e-6f) return; // Вырожденный отрезок нулевой длины
    const float invLen = 1.0f / std::sqrt(lenSq);
    const FloatPoint offset = FloatPoint(-delta.y, +delta.x) * invLen * thickness * 0.5f;
    const FloatPoint p0 = a + offset;
    const FloatPoint p1 = b + offset;
    const FloatPoint p2 = b - offset;
    const FloatPoint p3 = a - offset;
    renderer.drawIrregularQuad(p0, p1, p2, p3, color);
}
