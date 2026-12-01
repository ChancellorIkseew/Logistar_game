#pragma once
#include <array>
#include <cstdint>
#include <span>
#include "engine/math/math.hpp"
#include "star.hpp"

struct Image;

class HSpaceGrid {
public:
    static constexpr int   LINE = 1000;  // плиток по каждой оси
    static constexpr float GALAXY_HALF = 1000.f; // галактика [-1000, +1000]
    static constexpr float TILE = 2.f * GALAXY_HALF / float(LINE); // = 2.0

    HSpaceGrid() = default;

    static constexpr IntPoint worldToCell(FloatPoint worldPos) noexcept {
        int x = int((worldPos.x + GALAXY_HALF) / TILE);
        int y = int((worldPos.y + GALAXY_HALF) / TILE);
        x = mh::clamp(x, 0, LINE - 1);
        y = mh::clamp(y, 0, LINE - 1);
        return IntPoint(x, y);
    }

    static constexpr FloatPoint cellCenterToWorld(int x, int y) noexcept {
        return FloatPoint{
            (float(x) + 0.5f) * TILE - GALAXY_HALF,
            (float(y) + 0.5f) * TILE - GALAXY_HALF
        };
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
    Image toImage() const;
private:
    std::array<uint8_t, size_t(LINE * LINE)> m_cells{};
};
