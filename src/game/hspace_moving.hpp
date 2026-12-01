#pragma once
#include <cstdint>
#include <span>

struct HSpaceData;
struct Star;
class HSpaceGrid;

void moveShipsInHSpace(std::span<HSpaceData> hSPaceData, const HSpaceGrid& grid);
void jumpTo(HSpaceData& hsd, const Star& star, uint16_t index);
