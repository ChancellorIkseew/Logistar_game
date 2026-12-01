#pragma once
#include <cstdint>
#include <span>
#include <array>
#include <algorithm>
#include <cmath>
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "galaxy_generator.hpp"
#include "engine/render/image.hpp" // Image, setPixel

class HSpaceGrid {
public:
    // ===== Геометрия сетки =====
    static constexpr int   LINE = 1000;                              // плиток по каждой оси
    static constexpr float GALAXY_HALF = 1000.f;                            // галактика [-1000, +1000]
    static constexpr float TILE = 2.f * GALAXY_HALF / float(LINE);   // = 2.0

    // ===== Формула бонуса =====
    // b = m * MASS_COEF / r^POW   (см. DD; сейчас r²)
    static constexpr float MASS_COEF = 80.f;
    static constexpr float POW = 2.f;
    static constexpr float MIN_CONTRIBUTION = 0.5f;   // шумовой порог; ниже не пишем
    static constexpr int   MAX_INFLUENCE_RADIUS = 64;  // плиток; страховка от сверхмассивных
    static constexpr float MIN_R_TILE = 0.5f;   // защита от сингулярности в центре звезды (в плитках)

    // ===== Стратегия объединения вкладов =====
    // true  — сумма с насыщением (потенциал складывается; физично)
    // false — максимум (доминирует ближайшая массивная звезда; ограничен сверху)
    static constexpr bool  COMBINE_SUM = true;

    // ===== Хранилище =====
    std::array<uint8_t, size_t(LINE)* size_t(LINE)> cells{};

    HSpaceGrid() = default;

    // ===== Преобразования координат =====
    static constexpr IntPoint worldToCell(FloatPoint p) noexcept {
        int x = int((p.x + GALAXY_HALF) / TILE);
        int y = int((p.y + GALAXY_HALF) / TILE);
        if (x < 0)       x = 0;
        if (x >= LINE)   x = LINE - 1;
        if (y < 0)       y = 0;
        if (y >= LINE)   y = LINE - 1;
        return { x, y };
    }

    static constexpr FloatPoint cellCenterToWorld(int x, int y) noexcept {
        return FloatPoint{
            (float(x) + 0.5f) * TILE - GALAXY_HALF,
            (float(y) + 0.5f) * TILE - GALAXY_HALF
        };
    }

    static constexpr size_t indexOf(int x, int y) noexcept {
        return size_t(x) + size_t(y) * size_t(LINE);
    }

    uint8_t at(int x, int y) const noexcept { return cells[indexOf(x, y)]; }

    // Для рантайма: бонус в произвольной мировой точке.
    uint8_t atWorld(FloatPoint p) const noexcept {
        const IntPoint c = worldToCell(p);
        return cells[indexOf(c.x, c.y)];
    }

    // ===== Генерация =====
    void generate(std::span<const Star> stars) {
        cells.fill(0);

        for (const Star& star : stars) {
            const IntPoint center = worldToCell(star.pos);
            const float mass = float(star.mass);

            // Радиус влияния: где contribution = MIN_CONTRIBUTION.
            // r_max = (mass * MASS_COEF / MIN_CONTRIBUTION)^(1/POW)
            const float maxR_world = std::pow(mass * MASS_COEF / MIN_CONTRIBUTION, 1.f / POW);
            int influenceR = int(maxR_world / TILE) + 1;
            if (influenceR > MAX_INFLUENCE_RADIUS) influenceR = MAX_INFLUENCE_RADIUS;

            const int x0 = std::max(0, center.x - influenceR);
            const int x1 = std::min(LINE - 1, center.x + influenceR);
            const int y0 = std::max(0, center.y - influenceR);
            const int y1 = std::min(LINE - 1, center.y + influenceR);

            const float minR2 = (MIN_R_TILE * TILE) * (MIN_R_TILE * TILE);

            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) {
                    const FloatPoint cw = cellCenterToWorld(x, y);
                    const float dx = cw.x - star.pos.x;
                    const float dy = cw.y - star.pos.y;
                    float r2 = dx * dx + dy * dy;
                    if (r2 < minR2) r2 = minR2;

                    const float r_pow = (POW == 2.f) ? r2 : std::pow(std::sqrt(r2), POW);
                    const float contribution = mass * MASS_COEF / r_pow;
                    if (contribution < MIN_CONTRIBUTION) continue;

                    const size_t idx = indexOf(x, y);
                    if constexpr (COMBINE_SUM) {
                        const int sum = int(cells[idx]) + int(contribution + 0.5f);
                        cells[idx] = (sum >= 255) ? 255 : uint8_t(sum);
                    }
                    else {
                        const uint8_t c8 = (contribution >= 255.f) ? 255 : uint8_t(contribution + 0.5f);
                        if (c8 > cells[idx]) cells[idx] = c8;
                    }
                }
            }
        }
    }

    // ===== Визуализация =====
    Image toImage() const {
        std::vector<uint8_t> imageData(LINE * LINE);
        for (int y = 0; y < LINE; ++y) {
            for (int x = 0; x < LINE; ++x) {
                imageData[size_t(y) * LINE + size_t(x)] = cells[indexOf(x, y)];
            }
        }
        return Image(LINE, LINE, 1, std::move(imageData));
    }
};