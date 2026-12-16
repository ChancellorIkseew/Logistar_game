#pragma once
#include <span>
#include <cmath>
#include "engine/math/float_point.hpp"
#include "star.hpp"
#include "ship.hpp"

struct HSpaceData;
class Map;

// rspace — механики обычного пространства (внутри звёздной системы).
// Движение в гипере и в обычном пространстве — разные механики, разделены
// намеренно (см. hspace_moving.* и rspace_moving.*).
namespace rspace {

// Радиус звёздной системы: R = sqrt(mass) * SCALE.
// Единицы — локальные (внутри системы), НЕ световые годы. SCALE=150 — по запросу.
inline constexpr float SYSTEM_RADIUS_SCALE = 150.0f;

// Кольцо прыжка: корабль может войти в гипер, когда |localPos| ∈ [R, R*1.2].
inline constexpr float JUMP_RING_OUTER_FACTOR = 1.2f;

// Max скорость в обычном пространстве (ед/тик). НАСТРАИВАТЬ тут.
inline constexpr float MAX_NORMAL_SPEED = 1.0f;

// Допуски проверки «скорость ≈ max и направление ≈ к назначению».
inline constexpr float SPEED_ALIGN_EPS = 0.02f;  // |speed - MAX| < eps
inline constexpr float DIR_ALIGN_EPS   = 0.02f;  // 1 - dot(velDir, dirBC) < eps

// Радиус системы по звезде. inline — используется из нескольких единиц трансляции.
inline float systemRadius(const Star& star) {
    return std::sqrt(star.mass) * SYSTEM_RADIUS_SCALE;
}

// Шаг физики обычного пространства для всех кораблей:
//  - финал маршрута (currentStar==targetStar): тормозим до 0;
//  - иначе: разгон/поворот к dir_BC с удержанием в кольце (если вышли за 1.2R —
//    разворот к звезде).
// dt = 1 тик.
void moveShipsInRSpace(std::span<RSpaceData> ships, const Map& map);

// Проверка условий входа в гипер для одного корабля. Условия:
//   |localPos| ∈ [R, 1.2R]  И  |localVel| ≈ MAX  И  localVel ∥ dir_BC.
// Если выполнены — перекладывает rsd->hsd (inRSpace=false, inHSpace=true,
// считает basicVelocity по B->C) и возвращает true.
bool tryEnterHyperspace(RSpaceData& rsd, HSpaceData& hsd, const Map& map);

}  // namespace rspace
