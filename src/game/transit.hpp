#pragma once

// transit.hpp — расчёт проходимости и времени гиперперехода между звёздами.
//
// Контекст: DD HyperSpace. Прыжок между двумя массивными объектами,
// скорость в гипере = BASE_HYPERSPEED * hdPower * bonus(позиция).
// bonus предпосчитан в HSpaceGrid. Этот модуль отвечает на вопрос:
// можно ли пролететь прямым путём A->B и сколько это займёт времени.
//
// Важно:
//   - hdPower уже учитывает массу корабля (пересчитывается при изменении
//     конструкции или cargo). Не делить на mass внутри transit.
//   - Звёзды статичны; кэш рёбер не ведётся (потенциальное TODO).

#include <cstdint>
#include "engine/math/float_point.hpp"

class HSpaceGrid;

namespace transit {
    inline constexpr uint64_t INV_BASE_HYPERSPEED = 100;
    inline constexpr float BASE_HYPERSPEED = 1.f / float(INV_BASE_HYPERSPEED);

    struct PathResult {
        bool transital = false; // true, если весь путь проходим
        uint8_t minBonus = 0;
        uint32_t sumInvBonus = 0;
        uint32_t travelTicks = 0; // время в тиках; 0, если не transital
    };

    bool isPassable(uint8_t hdPower, uint8_t cellBonus) noexcept;
    PathResult computePathTransital(const HSpaceGrid& grid,
        FloatPoint starA, FloatPoint starB, uint8_t hdPower) noexcept;
}
