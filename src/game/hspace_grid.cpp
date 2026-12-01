/*

#include "hspace_grig.hpp"
//
#include <algorithm>

void HSpaceGrid::generate(std::span<const Star> stars) {
	for (const Star& star : stars) {
		const uint8_t bonus = uint8_t(star.mass * 10.f);
		const IntPoint pos(int(star.pos.x / 2.f + 500), int(star.pos.y / 2.f + 500));
		const size_t index = size_t(pos.x + pos.y * LINE);
		cells[index] = std::max<uint8_t>(cells[index], cells[index] + bonus);
	}
}
*/
