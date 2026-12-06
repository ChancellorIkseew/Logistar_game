#include "transit.hpp"
//
#include <array>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "star.hpp"
#include "hspace_grid.hpp"

// Целочисленные координаты только для маршрутизации. Звёзды хранятся во float,
// конвертируются в GridCoord один раз на входе в computePathTransital.
struct GridCoord {
    static constexpr int32_t SCALE = 256;  // 1 единица = 256 fixed-тиков (~0.004 ly при масштабе галактики)
    int32_t x, y;
    static constexpr GridCoord fromFloat(FloatPoint p) noexcept {
        return { int32_t(p.x * float(SCALE)), int32_t(p.y * float(SCALE)) };
    }
};

struct TransitConfig {
    // Минимальная скорость, при которой ячейка ещё проходима.
    // В единицах BASE_HYPERSPEED * hdPower * bonus.
    static constexpr uint32_t MIN_TRANSIT_SPEED = 8;

    // Базовая скорость гипера, одинакова для всех кораблей.
    // Без бонуса (bonus=1) корабль с hdPower=1 движется со скоростью
    // BASE_HYPERSPEED плиток/тик.
    static constexpr uint32_t BASE_HYPERSPEED = 1;

    // Порог bonus для данного hdPower. Ячейка проходима, если bonus >= threshold.
    // Корабль с достаточно большим hdPower может проходить через нулевые ячейки.
    // Ceiling-деление: (MIN + denom - 1) / denom.
    static constexpr uint8_t bonusThreshold(uint8_t hdPower) noexcept {
        if (hdPower == 0) return 255; // нет двигателя — ничего не проходим
        const uint32_t denom = BASE_HYPERSPEED * uint32_t(hdPower);
        uint32_t threshold = (MIN_TRANSIT_SPEED + denom - 1) / denom;
        return (threshold >= 255) ? 255 : uint8_t(threshold);
    }
};

// Fixed-point масштаб для 1/bonus. Используется в INV_BONUS_TABLE,
// И в формуле времени. Менять — только здесь.
static constexpr uint32_t INV_BONUS_ONE = 1u << 16;
// Перевод тиков в милли-тики. Используется в формуле времени и
// документируется в PathResult::travelTimeMilliticks.
static constexpr uint32_t MILLI_PER_TICK = 1000;


// invBonus[i] = 65536 / i в fixed-point 16.16. Используется для точного
// расчёта времени через Σ(1/bonus) — гармоническое среднее.
// avgBonus (арифметическое среднее) здесь не подходит: одна ячейка с
// bonus=1 доминирует во времени, и арифметическое среднее этого не видит.
// invBonus[0] = 0 — непроходимая ячейка не contribутит в сумму (но путь
// уже помечен как blocked через threshold).
static constexpr std::array<uint32_t, 256> makeInvBonusTable() noexcept {
    std::array<uint32_t, 256> t{};
    t[0] = 0;
    for (int i = 1; i < 256; ++i) {
        t[i] = INV_BONUS_ONE / uint32_t(i);
    }
    return t;
}

static constexpr std::array<uint32_t, 256> INV_BONUS_TABLE = makeInvBonusTable();

// Amanatides-Woo voxel traversal поверх HSpaceGrid.
//
// Симметрия: A->B и B->A дают побитово одинаковый результат, потому что
// целочисленное деление в C++ сохраняет (a/b) == (-a/-b). На tie
// (tMaxX == tMaxY) шагаем по диагонали после посещения боковых ячеек —
// фиксированное правило, одинаковое для обоих направлений.
//
// Параметр t в fixed-point 20.12 (1.0 = 2^20). tMax — значение t, при
// котором луч пересекает следующую границу по оси. tDelta — приращение t
// на одну ячейку.
transit::PathResult transit::computePathTransital(const HSpaceGrid& grid,
    const Star& a, const Star& b, uint8_t hdPower) noexcept {
    PathResult result{};
    result.transital = false;
    result.travelTimeMilliticks = 0;

    //TODO std::trunc after compiler update (MSVC std::trunc is not constexpr)
    static_assert(int64_t(HSpaceGrid::TILE) == HSpaceGrid::TILE);
    constexpr int64_t TILE_INT = int64_t(HSpaceGrid::TILE);
    constexpr int64_t TILE_FIXED = TILE_INT * GridCoord::SCALE;
    static_assert(TILE_FIXED > 0, "TILE_FIXED must be positive");

    const GridCoord ga = GridCoord::fromFloat(a.pos);
    const GridCoord gb = GridCoord::fromFloat(b.pos);

    const IntPoint c0 = HSpaceGrid::worldToCell(a.pos);
    const IntPoint c1 = HSpaceGrid::worldToCell(b.pos);

    int x = c0.x;
    int y = c0.y;

    const int stepX = (c1.x > c0.x) ? 1 : (c1.x < c0.x ? -1 : 0);
    const int stepY = (c1.y > c0.y) ? 1 : (c1.y < c0.y ? -1 : 0);

    // int64, чтобы избежать переполнения при умножении координат дальше.
    const int64_t ddx = int64_t(gb.x) - int64_t(ga.x);
    const int64_t ddy = int64_t(gb.y) - int64_t(ga.y);

    constexpr int64_t T_ONE = int64_t(1) << 20;
    constexpr int64_t T_INF = std::numeric_limits<int64_t>::max();

    const int64_t tDeltaX = (stepX != 0) ? (TILE_FIXED * T_ONE) / std::llabs(ddx) : T_INF;
    const int64_t tDeltaY = (stepY != 0) ? (TILE_FIXED * T_ONE) / std::llabs(ddy) : T_INF;

    // Начальные tMax: t при пересечении следующей границы по соответствующей оси.
    // Для stepX > 0 — правый край текущей ячейки; для stepX < 0 — левый.
    // dist и ddx одного знака -> результат положительный.
    auto initialTMaxX = [&] -> int64_t {
        if (stepX == 0) return T_INF;
        const int64_t cellLeftFixed = (int64_t(x) * TILE_INT - int64_t(HSpaceGrid::GALAXY_HALF))
            * GridCoord::SCALE;
        const int64_t boundary = (stepX > 0) ? (cellLeftFixed + TILE_FIXED) : cellLeftFixed;
        const int64_t dist = boundary - int64_t(ga.x);
        return (dist * T_ONE) / ddx;
        };
    auto initialTMaxY = [&] -> int64_t {
        if (stepY == 0) return T_INF;
        const int64_t cellBottomFixed = (int64_t(y) * TILE_INT - int64_t(HSpaceGrid::GALAXY_HALF))
            * GridCoord::SCALE;
        const int64_t boundary = (stepY > 0) ? (cellBottomFixed + TILE_FIXED) : cellBottomFixed;
        const int64_t dist = boundary - int64_t(ga.y);
        return (dist * T_ONE) / ddy;
        };

    int64_t tMaxX = initialTMaxX();
    int64_t tMaxY = initialTMaxY();

    const uint8_t threshold = TransitConfig::bonusThreshold(hdPower);

    bool     blocked = false;
    uint64_t sumInvBonus = 0;  // Σ(1/bonus) в 16.16 fixed-point, только traversed-ячейки
#ifdef TRANSIT_DEBUG
    uint8_t  minBonus = 255;
    uint32_t sumBonus = 0;
    uint32_t cellCount = 0;
#endif

    // isTraversed = true  -> ячейка пройдена по длине (влияет на время).
    // isTraversed = false -> side-ячейка supercover (нулевая длина, не влияет на время,
    //                       но влияет на blocked и minBonus).
    auto processCell = [&](int cx, int cy, bool isTraversed) {
        // Дополнительная безопасность grid.at не требуется.
        // Корабль всегда находится в переделах сетки.
        const uint8_t bonus = grid.at(cx, cy);
        if (bonus < threshold) blocked = true;
        if (isTraversed) sumInvBonus += INV_BONUS_TABLE[bonus];
#ifdef TRANSIT_DEBUG
        if (bonus < minBonus) minBonus = bonus;
        if (isTraversed) {
            sumBonus += bonus;
            ++cellCount;
        }
#endif
        };

    // Страховка от бесконечного цикла. Максимальный путь — диагональ галактики:
    // sqrt(2000^2+2000^2)/TILE ≈ 1415 ячеек. 8192 — с запасом на supercover.
    // sqrt не constexpr, поэтому нет прямого вычисления здесь
    constexpr int MAX_STEPS = 8192;
    int steps = 0;

    while (steps++ < MAX_STEPS) {
        processCell(x, y, true);

        if (x == c1.x && y == c1.y) break;

        if (tMaxX < tMaxY) {
            x += stepX;
            tMaxX += tDeltaX;
        }
        else if (tMaxY < tMaxX) {
            y += stepY;
            tMaxY += tDeltaY;
        }
        else {
            // Supercover: луч проходит точно через угол ячейки (tMaxX == tMaxY).
            // Посетить боковые ячейки (нулевая длина прохождения), затем шагнуть
            // по диагонали — диагональная ячейка будет обработана в начале
            // следующей итерации как traversed.
            processCell(x + stepX, y, false);
            processCell(x, y + stepY, false);
            x += stepX;
            y += stepY;
            tMaxX += tDeltaX;
            tMaxY += tDeltaY;
        }
    }

    result.transital = !blocked;

    // time_milli = TILE * MILLI_PER_TICK * Σ(1/bonus) / (BASE * hd)
    //            = TILE * MILLI_PER_TICK * sumInvBonus / (INV_BONUS_ONE * BASE * hd)
    // sumInvBonus в fixed-point с масштабом INV_BONUS_ONE, поэтому INV_BONUS_ONE
    // в знаменателе приводит его обратно к обычному числу.
    if (result.transital && hdPower > 0) {
        const uint64_t den = uint64_t(INV_BONUS_ONE) * uint64_t(TransitConfig::BASE_HYPERSPEED) * uint64_t(hdPower);
        const uint64_t num = uint64_t(TILE_INT) * MILLI_PER_TICK * sumInvBonus;
        result.travelTimeMilliticks = uint32_t(num / den);
    }

#ifdef TRANSIT_DEBUG
    result.minBonus = minBonus;
    result.avgBonus = (cellCount > 0) ? uint8_t(sumBonus / cellCount) : 0;
    result.cellCount = cellCount;
#endif
    return result;
}
