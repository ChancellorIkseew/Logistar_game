#pragma once
#include "game/hspace_graph.hpp"
#include "engine/render/renderer.hpp"

inline void drawLineAsQuad(Renderer& renderer, FloatPoint a, FloatPoint b, float thickness, uint32_t color) {
    const FloatPoint delta = b - a;
    const float lenSq = delta.x * delta.x + delta.y * delta.y;
    if (lenSq < 1e-6f) return; // Вырожденный отрезок нулевой длины

    // Единственный sqrt вместо atan2 + sin + cos
    const float invLen = 1.0f / std::sqrt(lenSq);
    const float halfThickness = thickness * 0.5f;

    // Нормаль, повёрнутая на 90 градусов и масштабированная на половину толщины
    const FloatPoint offset(
        -delta.y * invLen * halfThickness,
        delta.x * invLen * halfThickness
    );

    // Четыре вершины прямоугольника по порядку обхода (CCW / CW)
    const FloatPoint p0 = a + offset;
    const FloatPoint p1 = b + offset;
    const FloatPoint p2 = b - offset;
    const FloatPoint p3 = a - offset;

    renderer.drawIrregularQuad(p0, p1, p2, p3, color);
}

void drawHubs(Renderer& renderer, const HSpaceGraph& graph,
    std::span<const Star> stars, uint8_t previewHdPower, bool drawDetailedSubPaths) {
    const auto hubs = graph.getHubs();
    const auto& layer = graph.getLayer(previewHdPower);

    constexpr float    LINE_THICKNESS = 1.2f;       // В единицах мира (св. годах)
    constexpr uint32_t EDGE_COLOR = 0x00FFFF66; // Полупрозрачный голубой (RGBA)
    constexpr uint32_t HUB_COLOR = 0xFFFF00FF; // Ярко-жёлтый
    constexpr FloatPoint HUB_SIZE(5.0f, 5.0f);
    constexpr FloatPoint HUB_ORIGIN = HUB_SIZE * 0.5f;

    // 1. Связи (рёбра)
    for (HSpaceGraph::HubId h = 0; h < hubs.size(); ++h) {
        const FloatPoint pStart = hubs[h].pos;

        for (const auto& edge : layer.getEdges(h)) {
            if (edge.targetHub <= h) continue; // Рисуем каждое ребро только один раз

            if (!drawDetailedSubPaths) {
                drawLineAsQuad(renderer, pStart, hubs[edge.targetHub].pos, LINE_THICKNESS, EDGE_COLOR);
            }
            else {
                FloatPoint prev = pStart;
                for (HSpaceGraph::StarId sid : layer.getEdgePath(edge)) {
                    const FloatPoint curr = stars[sid].pos;
                    drawLineAsQuad(renderer, prev, curr, LINE_THICKNESS, EDGE_COLOR);
                    prev = curr;
                }
            }
        }
    }

    // 2. Маркеры хабов (поверх линий)
    for (const auto& hub : hubs) {
        renderer.drawRect(hub.pos, HUB_SIZE, HUB_ORIGIN, 0.0f, HUB_COLOR);
    }
}
