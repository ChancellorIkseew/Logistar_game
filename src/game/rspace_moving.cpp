#include "rspace_moving.hpp"
//
#include "map.hpp"
#include "engine/math/math.hpp"
#include "ship.hpp"

namespace {
FloatPoint normalizeSafe(FloatPoint v) {
    const float len = std::sqrt(v.x * v.x + v.y * v.y);
    if (len < 1e-9f) return FloatPoint(0.0f, 0.0f);
    return v * (1.0f / len);
}
float lengthOf(FloatPoint v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}
float dotOf(FloatPoint a, FloatPoint b) {
    return a.x * b.x + a.y * b.y;
}
// Подвести localVel к desiredVel, не быстрее чем на maneuverability за тик.
// Это и разгон, и торможение: thrust подаётся в сторону (desired-current),
// ограниченный по модулю maneuverability. В вакууме без гравиманёвров —
// минимальная реалистичная модель.
void steerToward(RSpaceData& rsd, FloatPoint desiredVel) {
    const FloatPoint deltaV = desiredVel - rsd.localVel;
    const float dLen = lengthOf(deltaV);
    if (dLen <= rsd.maneuverability) {
        rsd.localVel = desiredVel;
    } else {
        rsd.localVel += deltaV * (rsd.maneuverability / dLen);
    }
}
}  // namespace

void rspace::moveShipsInRSpace(std::span<RSpaceData> ships, const Map& map) {
    for (auto& rsd : ships) {
        if (!rsd.inRSpace) continue;

        const Star& B = map.getStarByIndex(rsd.currentStar);
        const float R = systemRadius(B);
        const float dist = lengthOf(rsd.localPos);

        if (rsd.currentStar == rsd.targetStar) {
            // Конечная точка маршрута: тормозим до остановки.
            steerToward(rsd, FloatPoint(0.0f, 0.0f));
            rsd.localPos += rsd.localVel;
            continue;
        }

        const Star& C = map.getStarByIndex(rsd.targetStar);
        // В локальной СК (B в 0,0) направление на C то же, что в галактической.
        const FloatPoint dirBC = normalizeSafe(C.pos - B.pos);

        // Целевая скорость: max в сторону назначения.
        FloatPoint desiredVel = dirBC * MAX_NORMAL_SPEED;
        // Минимальный подбор траектории: если вышли за внешнюю границу кольца —
        // разворачиваемся к звезде, чтобы вернуться в кольцо [R, 1.2R].
        if (dist > R * JUMP_RING_OUTER_FACTOR) {
            desiredVel = normalizeSafe(rsd.localPos) * (-MAX_NORMAL_SPEED);
        }

        steerToward(rsd, desiredVel);
        rsd.localPos += rsd.localVel;  // dt = 1 тик
    }
}

bool rspace::tryEnterHyperspace(RSpaceData& rsd, HSpaceData& hsd, const Map& map) {
    if (!rsd.inRSpace) return false;
    if (rsd.currentStar == rsd.targetStar) return false;  // следующего хода нет

    const Star& B = map.getStarByIndex(rsd.currentStar);
    const Star& C = map.getStarByIndex(rsd.targetStar);
    const float R = systemRadius(B);

    // 1) Корабль в кольце [R, 1.2R].
    const float dist = lengthOf(rsd.localPos);
    if (dist < R || dist > R * JUMP_RING_OUTER_FACTOR) return false;

    // 2) Скорость ≈ max.
    const float speed = lengthOf(rsd.localVel);
    if (speed < MAX_NORMAL_SPEED - SPEED_ALIGN_EPS) return false;

    // 3) Направление скорости ≈ к назначению (dir_BC).
    const FloatPoint dirBC = normalizeSafe(C.pos - B.pos);
    const FloatPoint velDir = (speed > 1e-9f) ? rsd.localVel * (1.0f / speed) : FloatPoint(0.f, 0.f);
    if (dotOf(velDir, dirBC) < 1.0f - DIR_ALIGN_EPS) return false;

    // Условия выполнены — вход в гипер к C.
    rsd.inRSpace = false;
    hsd.pos = B.pos;
    hsd.dest = C.pos;
    hsd.destStar = rsd.targetStar;
    hsd.inHSpace = true;
    const float jumpAngle = mh::atan(hsd.dest - hsd.pos);
    hsd.basicVelocity.x = std::cos(jumpAngle) * float(hsd.hdPower);
    hsd.basicVelocity.y = std::sin(jumpAngle) * float(hsd.hdPower);
    return true;
}
