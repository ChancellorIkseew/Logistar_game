#include "hspace_moving.hpp"
//
#include "engine/math/math.hpp"
#include "ship.hpp"
#include "hspace_grid.hpp"
#include "transit.hpp"

static float getBonus(FloatPoint position, const HSpaceGrid& grid) {
    return float(grid.atWorld(position)) * transit::BASE_HYPERSPEED;
}

void moveShipsInHSpace(std::span<HSpaceData> hSpaceData, const HSpaceGrid& grid) {
    for (auto& hsd : hSpaceData) {
        if (!hsd.inHSpace)
            continue;
        const FloatPoint prev = hsd.position;
        hsd.position += hsd.basicVelocity * getBonus(hsd.position, grid);
        const bool arrived = mh::containsUnordered(prev, hsd.position, hsd.dest);
        if (arrived) {
            hsd.position = hsd.dest;
            hsd.inHSpace = false;
        }
    }
}

// prototype
void jumpTo(HSpaceData& hsd, const Star& star, uint16_t index) {
    hsd.dest = star.pos;
    hsd.destStar = index;
    hsd.inHSpace = true;
    const float jumpAngle = mh::atan(hsd.dest - hsd.position);
    hsd.basicVelocity.x = std::cos(jumpAngle) * float(hsd.hdPower);
    hsd.basicVelocity.y = std::sin(jumpAngle) * float(hsd.hdPower);
}
