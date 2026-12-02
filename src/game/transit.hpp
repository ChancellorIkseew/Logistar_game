#pragma once
#include <cstdint>

struct Star;
class HSpaceGrid;

namespace transit {
    struct PathResult {
        bool     transital; // true если весь путь проходим для данного hdPower/mass
        uint8_t  minBonus;  // минимальный бонус по пути (определяет проходимость)
        uint8_t  avgBonus;  // средний бонус (для оценки времени в пути)
        uint32_t cellCount; // сколько ячеек пройдено (для диагностики)
    };
    PathResult computePathTransital(const HSpaceGrid& grid, const Star& a, const Star& b, uint8_t hdPower) noexcept;
}
