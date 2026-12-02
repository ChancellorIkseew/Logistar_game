// path_traversal.hpp — расчёт проходимости прямого гиперпути между звёздами.
//
// Архитектура:
//   - Звёзды хранятся во float, но для расчёта ребра конвертируются в GridCoord
//     один раз. Дальше весь обход — в целых.
//   - Amanatides-Woo (voxel traversal): посещает ячейки HSpaceGrid вдоль отрезка.
//   - Параметр t в fixed-point 20.12, без float-округлений.
//   - Симметрия: A→B и B→A дают побитово одинаковый результат, потому что
//     и числитель, и знаменатель в tMax меняют знак одновременно, а
//     целочисленное деление в C++ сохраняет это: (a/b) == (-a/-b).

#include "transit.hpp"
//
#include <cstdlib>
#include <limits>
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "star.hpp"
#include "hspace_grid.hpp"

struct GridCoord {
    static constexpr int32_t SCALE = 256;  // 1 единица = 256 fixed-тиков (~0.004 ly)
    int32_t x;
    int32_t y;

    static constexpr GridCoord fromFloat(FloatPoint p) noexcept {
        return { int32_t(p.x * float(SCALE)), int32_t(p.y * float(SCALE)) };
    }
};

// ============================================================
// 2. Параметры проходимости
// ============================================================
//
// Модель из DD:
//   speed_in_cell = bonus * hdPower / mass
//   ячейка блокирует путь, если speed < MIN_TRAVERSE_SPEED
//   эквивалентно: bonus < (MIN_TRAVERSE_SPEED * mass) / hdPower
//
// hdPower и mass — uint8_t, чтобы:
//   - сравнение было точным (целые числа)
//   - значение бонуса из сетки (тоже uint8_t) сравнивалось напрямую
//   - не возникало переполнений: MIN_TRAVERSE_SPEED * mass <= 255*255 < 2^16

struct TraverseConfig {
    static constexpr uint32_t MIN_TRANSIT_SPEED = 8;

    // Порог бонуса для данного hdPower и mass.
    // Ячейка проходима, если bonus >= threshold.
    // Возвращает 255, если порог выше диапазона uint8_t — путь непроходим вообще.
    static constexpr uint8_t bonusThreshold(uint8_t hdPower) noexcept {
        if (hdPower == 0) return 255;       // нет двигателя — ничего не проходим
        const uint32_t threshold = (MIN_TRANSIT_SPEED) / uint32_t(hdPower);
        return (threshold >= 255) ? 255 : uint8_t(threshold);
    }
};

transit::PathResult transit::computePathTransital(const HSpaceGrid& grid,
    const Star& a, const Star& b, uint8_t hdPower) noexcept {
    PathResult result{ .transital = false, .minBonus = 255, .avgBonus = 0, .cellCount = 0 };

    // --- Концы отрезка в целочисленных координатах ---
    const GridCoord ga = GridCoord::fromFloat(a.pos);
    const GridCoord gb = GridCoord::fromFloat(b.pos);

    // --- Индексы ячеек в системе HSpaceGrid ---
    const IntPoint c0 = HSpaceGrid::worldToCell(a.pos);
    const IntPoint c1 = HSpaceGrid::worldToCell(b.pos);

    int x = c0.x;
    int y = c0.y;

    // --- Направления обхода ---
    const int stepX = (c1.x > c0.x) ? 1 : (c1.x < c0.x ? -1 : 0);
    const int stepY = (c1.y > c0.y) ? 1 : (c1.y < c0.y ? -1 : 0);

    // --- Разница в fixed-координатах (int64, чтобы избежать переполнения) ---
    const int64_t ddx = int64_t(gb.x) - int64_t(ga.x);
    const int64_t ddy = int64_t(gb.y) - int64_t(ga.y);

    // --- Размер плитки в fixed-координатах: TILE * SCALE = 2 * 256 = 512 ---
    constexpr int64_t TILE_FIXED = int64_t(HSpaceGrid::TILE * float(GridCoord::SCALE));

    // --- Параметр t в fixed-point 20.12 (1.0 = 2^20) ---
    // tMax  — значение t, при котором луч пересекает следующую границу по оси.
    // tDelta — приращение t на одну ячейку по оси.
    constexpr int64_t T_ONE = int64_t(1) << 20;
    constexpr int64_t T_INF = std::numeric_limits<int64_t>::max();

    // tDelta = TILE_FIXED * T_ONE / |ddx|
    const int64_t tDeltaX = (stepX != 0) ? (TILE_FIXED * T_ONE) / std::llabs(ddx) : T_INF;
    const int64_t tDeltaY = (stepY != 0) ? (TILE_FIXED * T_ONE) / std::llabs(ddy) : T_INF;

    // --- Начальные tMax: t при пересечении следующей границы ---
    // Для stepX > 0: следующая граница — правый край текущей ячейки.
    // Для stepX < 0: левый край.
    // boundaryX_fixed = (x * TILE - GALAXY_HALF) * SCALE [+ TILE_FIXED если stepX > 0]
    auto initialTMaxX = [&]() -> int64_t {
        if (stepX == 0) return T_INF;
        const int64_t cellLeftFixed = (int64_t(x) * HSpaceGrid::TILE - HSpaceGrid::GALAXY_HALF)
            * GridCoord::SCALE;
        const int64_t boundary = (stepX > 0) ? (cellLeftFixed + TILE_FIXED) : cellLeftFixed;
        const int64_t dist = boundary - int64_t(ga.x);
        // dist и ddx одного знака → результат положительный.
        // Симметрия A↔B: оба меняют знак → (a/b) == (-a/-b) в C++ integer division.
        return (dist * T_ONE) / ddx;
        };
    auto initialTMaxY = [&]() -> int64_t {
        if (stepY == 0) return T_INF;
        const int64_t cellBottomFixed = (int64_t(y) * HSpaceGrid::TILE - HSpaceGrid::GALAXY_HALF)
            * GridCoord::SCALE;
        const int64_t boundary = (stepY > 0) ? (cellBottomFixed + TILE_FIXED) : cellBottomFixed;
        const int64_t dist = boundary - int64_t(ga.y);
        return (dist * T_ONE) / ddy;
        };

    int64_t tMaxX = initialTMaxX();
    int64_t tMaxY = initialTMaxY();

    // --- Порог бонуса для данного hdPower/mass ---
    const uint8_t threshold = TraverseConfig::bonusThreshold(hdPower);

    uint8_t  minBonus = 255;
    uint32_t sumBonus = 0;
    uint32_t cellCount = 0;
    bool     blocked = false;

    // --- Страховка от бесконечного цикла ---
    // Максимальный путь — по диагонали галактики: sqrt(2000²+2000²)/TILE ≈ 1415 ячеек.
    constexpr int MAX_STEPS = 8192;
    int steps = 0;

    while (steps++ < MAX_STEPS) {
        // Текущая ячейка.
        const uint8_t bonus = grid.at(x, y);
        if (bonus < minBonus) minBonus = bonus;
        sumBonus += bonus;
        ++cellCount;

        if (bonus < threshold) {
            blocked = true;
            // Не break: собираем полную статистику пути — пригодится для UI
            // и для оценки «насколько непроходим» (одна ячейка нулевого бонуса
            // или половина пути).
        }

        // Достигли конечной ячейки?
        if (x == c1.x && y == c1.y) break;

        // Шаг к следующей ячейке.
        // На равенстве (tMaxX == tMaxY) — шагаем по X (фиксированное правило).
        // Это симметрично: A→B и B→A видят одинаковое равенство.
        if (tMaxX <= tMaxY) {
            x += stepX;
            tMaxX += tDeltaX;
        }
        else {
            y += stepY;
            tMaxY += tDeltaY;
        }
    }

    result.minBonus = minBonus;
    result.cellCount = cellCount;
    result.avgBonus = (cellCount > 0) ? uint8_t(sumBonus / cellCount) : 0;
    result.transital = !blocked && cellCount > 0;
    return result;
}
