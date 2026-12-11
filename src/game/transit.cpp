#include "transit.hpp"
//
#include <array>
#include <limits>
#include "engine/math/math.hpp"
#include "hspace_grid.hpp"

// Fixed-point масштаб для 1/bonus. Используется в INV_BONUS_TABLE,
// формуле времени и формуле проходимости клетки. Менять — только здесь.
static constexpr uint32_t INV_BONUS_ONE = 1u << 16;

// invBonus[i] = 65536 / i в fixed-point 16.16. Используется для точного
// расчёта времени через Σ(1/bonus) — гармоническое среднее.
// avgBonus (арифметическое среднее) здесь не подходит: одна ячейка с
// bonus=1 доминирует во времени, и арифметическое среднее этого не видит.
// invBonus[0] = 0 — непроходимая ячейка не увеличивает sumInvBonus (но
// путь уже помечен как blocked через transit::isPassable).
static constexpr std::array<uint32_t, 256> makeInvBonusTable() noexcept {
    std::array<uint32_t, 256> t{};
    t[0] = 0; // Значение не используется.
    for (int i = 1; i < 256; ++i) {
        t[i] = INV_BONUS_ONE / uint32_t(i);
    }
    return t;
}

static constexpr std::array<uint32_t, 256> INV_BONUS_TABLE = makeInvBonusTable();

bool transit::isPassable(uint8_t hdPower, uint8_t cellBonus) noexcept {
    // HD_POWER_COEF можно менять для изменения баланса игры.
    // При HD_POWER_COEF 1024 и INV_BONUS_ONE 65536 (MIN_PRODUCT = 64):
    // hdPower 1 проходит ячейки с cellBonus >= 64.
    // hdPower 128 проходит ячейки с cellBonus >= 1 (всю запечённую сетку).
    constexpr uint32_t HD_POWER_COEF = 1024;
    constexpr uint16_t MIN_PRODUCT = uint16_t(INV_BONUS_ONE / HD_POWER_COEF);
    static_assert(MIN_PRODUCT == 64); // проверка желаемого значения MIN_PRODUCT
    return uint16_t(hdPower) * uint16_t(cellBonus) >= MIN_PRODUCT;
}

// ЭТАП 1: Квантование и привязка к сетке (Единственная точка контакта с float)
struct QuantizedPoint {
    // 1 единица = 256 fixed-тиков (~0.004 ly при масштабе галактики)
    static constexpr int32_t FIXED_SCALE = 256;
    int32_t cellX, cellY;   // Инвариант ESBMC: [7 .. 992] для pos ∈ [15.f .. 1985.f]
    int32_t fixedX, fixedY; // Инвариант ESBMC: [cell * 512 .. cell * 512 + 511]
};

// Доказательство для ESBMC:
// Предусловие: 15.0f <= p.x <= 1985.0f, 15.0f <= p.y <= 1985.0f, TILE == 2.f.
// Постусловие: 7 <= cellX, cellY <= 992;
//              cellX * 512 <= fixedX <= cellX * 512 + 511 (аналогично для Y).
// Гарантирует 100% совпадение стартовой/финишной ячейки с HSpaceGrid::worldToCell(p).
static constexpr QuantizedPoint quantizePos(FloatPoint p) noexcept {
    //TODO std::trunc after compiler update (MSVC std::trunc is not constexpr)
    static_assert(int64_t(HSpaceGrid::TILE) == HSpaceGrid::TILE);
    constexpr int32_t TILE_INT = int32_t(HSpaceGrid::TILE);
    constexpr int32_t TILE_FIXED = TILE_INT * QuantizedPoint::FIXED_SCALE;
    static_assert(TILE_FIXED > 0, "TILE_FIXED must be positive");

    constexpr int32_t MIN_CELL = 15 / TILE_INT;   // 7
    constexpr int32_t MAX_CELL = 1985 / TILE_INT; // 992

    const IntPoint rawCell = HSpaceGrid::worldToCell(p);
    const int32_t cx = mh::clamp(rawCell.x, MIN_CELL, MAX_CELL);
    const int32_t cy = mh::clamp(rawCell.y, MIN_CELL, MAX_CELL);

    // Зажимаем квантованную координату строго внутрь границ ячейки [cellMin .. cellMax],
    // устраняя расхождение округления float * 256 и float / TILE на стыках тайлов.
    auto clampInCell = [](float v, int32_t cell) constexpr noexcept -> int32_t {
        const int32_t cellMin = cell * TILE_FIXED;
        const int32_t cellMax = cellMin + TILE_FIXED - 1;
        const int32_t q = int32_t(v * float(QuantizedPoint::FIXED_SCALE));
        return mh::clamp(q, cellMin, cellMax);
        };

    return { cx, cy, clampInCell(p.x, cx), clampInCell(p.y, cy) };
}

// ЭТАП 2: Инициализация параметров оси обхода (By-Design без деления на ноль)
struct AxisSetup {
    int32_t cStart; // Инвариант ESBMC: [7 .. 992]
    int32_t cEnd;   // Инвариант ESBMC: [7 .. 992]
    int32_t step;   // Инвариант ESBMC: {-1, 0, 1} (для оси X после канонизации только {0, 1})
    int64_t tileMax;   // Инвариант ESBMC: >= 0 или T_INF
    int64_t tileDelta; // Инвариант ESBMC: > 0 или T_INF
};

// Доказательство для ESBMC:
// 1. Так как qStart ∈ [cStart * 512 .. cStart * 512 + 511] и qEnd ∈ [cEnd * 512 .. cEnd * 512 + 511],
//    при cStart != cEnd отрезки значений qStart и qEnd не пересекаются -> absDd >= 1.
// 2. Следовательно, при step != 0 знаменатель absDd строго > 0 (деление на 0 невозможно by design).
// 3. dist >= 1 и absDd >= 1 -> tileMax >= 0 и tileDelta > 0.
static constexpr AxisSetup setupAxis(int32_t cStart, int32_t cEnd, int32_t qStart, int32_t qEnd) noexcept {
    constexpr int64_t TILE_INT = int64_t(HSpaceGrid::TILE);
    constexpr int64_t TILE_FIXED = TILE_INT * QuantizedPoint::FIXED_SCALE;
    // Параметр t в fixed-point 20.12 (1.0 = 2^20). tileMax — значение t, при
    // котором луч пересекает следующую границу по оси. tileDelta — приращение t
    // на одну ячейку.
    constexpr int64_t T_ONE = int64_t(1) << 20;
    constexpr int64_t T_INF = std::numeric_limits<int64_t>::max();

    if (cStart == cEnd) return { cStart, cEnd, 0, T_INF, T_INF };

    // int64, чтобы избежать переполнения при умножении координат дальше.
    const int64_t cellMinFixed = int64_t(cStart) * TILE_FIXED;

    if (cEnd > cStart) {
        // Шаг вправо/вниз (step = +1): пересекаем правый/нижний край текущей ячейки.
        const int64_t absDd = int64_t(qEnd) - int64_t(qStart);
        const int64_t dist = (cellMinFixed + TILE_FIXED) - int64_t(qStart);
        return { cStart, cEnd, 1, (dist * T_ONE) / absDd, (TILE_FIXED * T_ONE) / absDd };
    }
    else {
        // Шаг вверх (step = -1, возможно только для оси Y при qEnd.x > qStart.x):
        // пересекаем верхний край текущей ячейки.
        const int64_t absDd = int64_t(qStart) - int64_t(qEnd);
        const int64_t dist = int64_t(qStart) - cellMinFixed;
        return { cStart, cEnd, -1, (dist * T_ONE) / absDd, (TILE_FIXED * T_ONE) / absDd };
    }
}

// ЭТАП 3: Обход вокселей Amanatides-Woo (Инвариант границ сетки [0 .. 999])
struct TraversalAccum {
    bool blocked;
    uint8_t minBonus;
    uint64_t sumInvBonus; // Инвариант ESBMC: <= 8192 * 65536 = 536 870 912
};

// Доказательство для ESBMC:
// На каждой итерации цикла
// x ∈ [min(axisX.cStart, axisX.cEnd), max(axisX.cStart, axisX.cEnd)] ⊂ [7 .. 992] и
// y ∈ [min(axisY.cStart, axisY.cEnd), max(axisY.cStart, axisY.cEnd)] ⊂ [7 .. 992].
// Ветка supercover выполняется только при canStepX && canStepY, поэтому обращения
// (x + axisX.step, y) и (x, y + axisY.step) гарантированно лежат внутри [7 .. 992] ⊂ [0 .. 999].
static TraversalAccum traverseGrid(const HSpaceGrid& grid,
    AxisSetup axisX, AxisSetup axisY, uint8_t hdPower) noexcept {
    TraversalAccum acc{};
    acc.blocked = false;
    acc.minBonus = 255;
    acc.sumInvBonus = 0;  // Σ(1/bonus) в 16.16 fixed-point, только traversed-ячейки

    int32_t x = axisX.cStart;
    int32_t y = axisY.cStart;
    int64_t tileMaxX = axisX.tileMax;
    int64_t tileMaxY = axisY.tileMax;

    // isTraversed = true->ячейка пройдена по длине(влияет на время).
    // isTraversed = false -> side-ячейка supercover (нулевая длина, не влияет на время, но влияет на blocked).
    auto visitCell = [&](int32_t cx, int32_t cy, bool isTraversed) noexcept {
        // Дополнительная безопасность grid.at не требуется.
        // Корабль всегда находится в переделах сетки.
        const uint8_t cellBonus = grid.at(cx, cy);
        if (!transit::isPassable(hdPower, cellBonus)) acc.blocked = true;
        if (isTraversed) acc.sumInvBonus += INV_BONUS_TABLE[cellBonus];
        acc.minBonus = mh::min(acc.minBonus, cellBonus);
        };

    // Страховка от бесконечного цикла. Максимальный путь — диагональ галактики:
    // sqrt(2000^2+2000^2)/TILE ≈ 1415 ячеек. 8192 — с запасом на supercover.
    // sqrt не constexpr, поэтому нет прямого вычисления здесь
    constexpr int32_t MAX_STEPS = 8192;
    int32_t steps = 0;

    while (steps++ < MAX_STEPS) {
        visitCell(x, y, true);

        if (x == axisX.cEnd && y == axisY.cEnd) break;

        // Предотвращаем выход за целевую координату по каждой из осей при погрешностях квантования
        const bool canStepX = (x != axisX.cEnd);
        const bool canStepY = (y != axisY.cEnd);

        if (canStepX && (!canStepY || tileMaxX < tileMaxY)) {
            x += axisX.step;
            tileMaxX += axisX.tileDelta;
        }
        else if (canStepY && (!canStepX || tileMaxY < tileMaxX)) {
            y += axisY.step;
            tileMaxY += axisY.tileDelta;
        }
        else {
            // Supercover: луч проходит точно через угол ячейки (tileMaxX == tileMaxY).
            // Посетить боковые ячейки (нулевая длина прохождения), затем шагнуть
            // по диагонали — диагональная ячейка будет обработана в начале
            // следующей итерации как traversed.
            visitCell(x + axisX.step, y, false);
            visitCell(x, y + axisY.step, false);
            x += axisX.step;
            y += axisY.step;
            tileMaxX += axisX.tileDelta;
            tileMaxY += axisY.tileDelta;
        }
    }
    return acc;
}

// ЭТАП 4: Расчёт итогового результата (Без переполнений и сужения типов)
// Доказательство для ESBMC:
// При !acc.blocked каждая посещённая ячейка прошла isPassable -> hdPower >= 1 и bonus >= 1.
// Максимальное значение num <= 2 * 100 * (8192 * 65536) = 107'374'182'400 (< UINT64_MAX).
// Минимальное значение den >= 65536 * 1 = 65536 (деление на 0 невозможно).
// Результат num / den <= 1'638'400 (< UINT32_MAX, усечение uint32_t безопасно).
static constexpr transit::PathResult finalizeResult(const TraversalAccum& acc, uint8_t hdPower) noexcept {
    constexpr uint64_t TILE_INT = uint64_t(HSpaceGrid::TILE);
    transit::PathResult result{};
    result.transital = !acc.blocked;
    result.minBonus = acc.minBonus;
    result.sumInvBonus = acc.sumInvBonus;
    result.travelTicks = 0;
    // time_milli = TILE * INV_BASE_HYPERSPEED * Σ(1/bonus) / (hdPower)
    //            = TILE * INV_BASE_HYPERSPEED * sumInvBonus / (INV_BONUS_ONE * hdPower)
    // sumInvBonus в fixed-point с масштабом INV_BONUS_ONE, поэтому INV_BONUS_ONE
    // в знаменателе приводит его обратно к обычному числу.
    if (result.transital && hdPower > 0) {
        const uint64_t den = uint64_t(INV_BONUS_ONE) * uint64_t(hdPower);
        const uint64_t num = TILE_INT * transit::INV_BASE_HYPERSPEED * acc.sumInvBonus;
        result.travelTicks = uint32_t(num / den);
    }
    return result;
}

// Amanatides-Woo voxel traversal поверх HSpaceGrid.
//
// Симметрия: A->B и B->A дают побитово одинаковый результат благодаря
// лексикографической канонизации квантованных точек (qA, qB) перед обходом
// сетки. Это устраняет расхождение фазы пересечения границ тайлов при
// развороте направления луча.
transit::PathResult transit::computePathTransital(const HSpaceGrid& grid,
    FloatPoint starA, FloatPoint starB, uint8_t hdPower) noexcept {
    if (hdPower < 1) return transit::PathResult{};
    QuantizedPoint qA = quantizePos(starA);
    QuantizedPoint qB = quantizePos(starB);
    // Канонизация направления по целочисленным координатам:
    // гарантирует qA.fixedX <= qB.fixedX (и qA.cellX <= qB.cellX).
    if (qB.fixedX < qA.fixedX || (qB.fixedX == qA.fixedX && qB.fixedY < qA.fixedY))
        std::swap(qA, qB);
    const AxisSetup axisX = setupAxis(qA.cellX, qB.cellX, qA.fixedX, qB.fixedX);
    const AxisSetup axisY = setupAxis(qA.cellY, qB.cellY, qA.fixedY, qB.fixedY);
    const TraversalAccum acc = traverseGrid(grid, axisX, axisY, hdPower);
    return finalizeResult(acc, hdPower);
}
