#pragma once
#include <bit>
#include <cmath>
#include <cstdint>
#include "engine/custom_stl/inplace_vector.hpp"
#include "engine/math/float_point.hpp"
#include "texture_rect.hpp"

struct Vertex {
    float x, y;     // position
    float u, v;     // texcoord
    uint32_t color; // ARGB
    float tx, ty;   // local coords in texture rect
};

class RenderGeometry {
public:
    static constexpr size_t MAX_SPRITES = 10000;
    static constexpr size_t MAX_VERTICES = MAX_SPRITES * 4;
    static constexpr size_t MAX_INDICES = MAX_SPRITES * 6;
private:
    InplaceVector<Vertex, MAX_VERTICES> vertexAccumulator;
public:
    RenderGeometry() = default;

    bool full() const noexcept {
        return vertexAccumulator.full();
    }
    bool empty() const noexcept {
        return vertexAccumulator.empty();
    }
    const Vertex* data() const noexcept {
        return vertexAccumulator.data();
    }
    size_t spriteCount() const noexcept {
        return vertexAccumulator.size() / 4;
    }
    void clear() noexcept {
        vertexAccumulator.clear();
    }

    void addIrregularQuad(const TextureRect& textureRect,
        const FloatPoint p0, const FloatPoint p1,
        const FloatPoint p2, const FloatPoint p3,
        const uint32_t colorRGBA)
    {
        Vertex quad[4];

        quad[0].x = p0.x; quad[0].y = p0.y;
        quad[1].x = p1.x; quad[1].y = p1.y;
        quad[2].x = p2.x; quad[2].y = p2.y;
        quad[3].x = p3.x; quad[3].y = p3.y;

        float uMax = textureRect.x + textureRect.w;
        float vMax = textureRect.y + textureRect.h;

        quad[0].u = textureRect.x; quad[0].v = textureRect.y;
        quad[1].u = uMax;          quad[1].v = textureRect.y;
        quad[2].u = uMax;          quad[2].v = vMax;
        quad[3].u = textureRect.x; quad[3].v = vMax;

        const uint32_t colorARGB = std::rotr(colorRGBA, 8);
        quad[0].color = colorARGB;
        quad[1].color = colorARGB;
        quad[2].color = colorARGB;
        quad[3].color = colorARGB;

        quad[0].tx = p0.x; quad[0].ty = p0.y; // World positions,
        quad[1].tx = p1.x; quad[1].ty = p1.y; // not local coords
        quad[2].tx = p2.x; quad[2].ty = p2.y; // in texture rect.
        quad[3].tx = p3.x; quad[3].ty = p3.y;

        vertexAccumulator.push_back(quad[0]);
        vertexAccumulator.push_back(quad[1]);
        vertexAccumulator.push_back(quad[2]);
        vertexAccumulator.push_back(quad[3]);
    }

    void addQuad(const TextureRect& textureRect,
        const FloatPoint position, const FloatPoint size,
        const FloatPoint origin, const float angleRad,
        const uint32_t colorRGBA)
    {
        float localX[4] = { 0.f - origin.x, size.x - origin.x, size.x - origin.x, 0.f - origin.x };
        float localY[4] = { 0.f - origin.y, 0.f - origin.y, size.y - origin.y, size.y - origin.y };

        Vertex quad[4];

        if (std::abs(angleRad) > 0.00001f) {
            float cosA = std::cos(angleRad);
            float sinA = std::sin(angleRad);

            for (int i = 0; i < 4; ++i) {
                quad[i].x = position.x + (localX[i] * cosA - localY[i] * sinA);
                quad[i].y = position.y + (localX[i] * sinA + localY[i] * cosA);
            }
        }
        else {
            for (int i = 0; i < 4; ++i) {
                quad[i].x = position.x + localX[i];
                quad[i].y = position.y + localY[i];
            }
        }

        float uMax = textureRect.x + textureRect.w;
        float vMax = textureRect.y + textureRect.h;

        quad[0].u = textureRect.x; quad[0].v = textureRect.y;
        quad[1].u = uMax;          quad[1].v = textureRect.y;
        quad[2].u = uMax;          quad[2].v = vMax;
        quad[3].u = textureRect.x; quad[3].v = vMax;

        const uint32_t colorARGB = std::rotr(colorRGBA, 8);
        quad[0].color = colorARGB;
        quad[1].color = colorARGB;
        quad[2].color = colorARGB;
        quad[3].color = colorARGB;

        quad[0].tx = 0.f;    quad[0].ty = 0.f;
        quad[1].tx = size.x; quad[1].ty = 0.f;
        quad[2].tx = size.x; quad[2].ty = size.y;
        quad[3].tx = 0.f;    quad[3].ty = size.y;

        vertexAccumulator.push_back(quad[0]);
        vertexAccumulator.push_back(quad[1]);
        vertexAccumulator.push_back(quad[2]);
        vertexAccumulator.push_back(quad[3]);
    }
};
