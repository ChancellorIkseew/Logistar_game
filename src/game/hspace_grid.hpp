#pragma once
#include <array>
#include <cstdint>
#include <span>
#include "engine/math/math.hpp"
#include "star.hpp"

struct Image;

class HSpaceGrid {
public:
    static constexpr int   LINE = 1000; // плиток по каждой оси
    static constexpr float TILE = 2.f;
    
    HSpaceGrid() = default;

    static constexpr IntPoint worldToCell(FloatPoint worldPos) noexcept {
        return mh::toInt(worldPos / TILE);
    }

    static constexpr FloatPoint cellCenterToWorld(int x, int y) noexcept {
        return FloatPoint((float(x) + 0.5f) * TILE, (float(y) + 0.5f) * TILE);
    }

    static constexpr size_t indexOf(int x, int y) noexcept {
        return size_t(x + y * LINE);
    }

    uint8_t at(int x, int y) const noexcept { return m_cells[indexOf(x, y)]; }

    // Для рантайма: бонус в произвольной мировой точке.
    uint8_t atWorld(FloatPoint worldPos) const noexcept {
        const IntPoint c = worldToCell(worldPos);
        return m_cells[indexOf(c.x, c.y)];
    }

    void generate(std::span<const Star> stars);
    void fill(std::span<const uint8_t> vals); // тест
    Image toImage() const;
private:
    std::array<uint8_t, size_t(LINE * LINE)> m_cells{};
};
