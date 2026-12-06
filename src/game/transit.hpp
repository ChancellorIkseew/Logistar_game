#pragma once

// transit.hpp — расчёт проходимости и времени гиперперехода между звёздами.
//
// Контекст: DD HyperSpace. Прыжок между двумя массивными объектами,
// скорость в гипере = BASE_HYPERSPEED * hdPower * bonus(позиция).
// bonus предпосчитан в HSpaceGrid. Этот модуль отвечает на вопрос:
// можно ли пролететь прямым путём A→B и сколько это займёт времени.
//
// Важно:
//   - hdPower уже учитывает массу корабля (пересчитывается при изменении
//     конструкции или cargo). Не делить на mass внутри transit.
//   - Звёзды статичны; кэш рёбер не ведётся (потенциальное TODO).

#include <cstdint>

struct Star;
class HSpaceGrid;

namespace transit {
    struct PathResult {
        bool     transital;             // true, если весь путь проходим
        uint32_t travelTimeMilliticks;  // время в 1/1000 тика; 0, если не transital
#ifdef TRANSIT_DEBUG
        uint8_t  minBonus;              // минимальный bonus по пути (включая side-ячейки supercover)
        uint8_t  avgBonus;              // средний bonus по traversed-ячейкам (арифметическое)
        uint32_t cellCount;             // число traversed-ячеек (без side-ячеек supercover)
#endif
    };

    PathResult computePathTransital(const HSpaceGrid& grid, const Star& a, const Star& b, uint8_t hdPower) noexcept;
}
