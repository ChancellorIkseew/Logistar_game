#include "frontend.hpp"
//
#include <format>
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "level.hpp"

void frontend::drawStarInfo(Level& level) {
    const FloatPoint world_pos = level.getCamera().fromScreenToMap(pw::global::input->getMouseCoord());
    auto star = level.getMap().findNearestStar(world_pos);
    if (!star)
        return;

    pw::Canvas l(IntPoint(150, 120));
    pw::label(l, std::format("X:    {}", star->pos.x));
    pw::label(l, std::format("Y:    {}", star->pos.y));
    pw::label(l, std::format("Name: {}{}-{}", char('A' + char((star->pos.x + 1000.f) / 100.f)),
        int((star->pos.y + 1000.f) / 100.f), star->index_in_chunk + 1));
}

void frontend::update(Engine& engine) {
    pw::global::update(engine);
}
