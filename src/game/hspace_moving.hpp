#pragma once
#include <cstdint>
#include <span>

struct HSpaceData;
class Map;
class Star;

void moveShipsInHSpace(std::span<HSpaceData> hSPaceData, const Map& map);
void jumpTo(HSpaceData& hsd, const Star& star, uint16_t index);
