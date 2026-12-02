#include "frontend.hpp"
//
#include <format>
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "level.hpp"

static TextureRect x1_btn = {};

void frontend::drawCheckboxPanel(Level& level) {
    pw::Canvas c({ .size = { 200, 50 }, .pos = { 0, -50 } });
    pw::iconCheckbox(c, level.showHSpaceGrid, x1_btn);
}

void frontend::drawStarInfo(Level& level) {
    const FloatPoint world_pos = level.getCamera().fromScreenToMap(pw::global::input->getMouseCoord());
    auto star = level.getMap().findNearestStar(world_pos);
    if (!star)
        return;

    pw::Canvas c({ .size = { 150, 120 }, .pos = { 0, 0 } });
    pw::label(c, std::format("X:    {}", star->pos.x));
    pw::label(c, std::format("Y:    {}", star->pos.y));
    pw::label(c, std::format("Name: {}{}-{}", char('A' + char((star->pos.x + 1000.f) / 100.f)),
        int((star->pos.y + 1000.f) / 100.f), star->index_in_chunk + 1));

    pw::icon(c, x1_btn);
}

void frontend::update(Engine& engine) {
    pw::global::update(engine);
    x1_btn = engine.getAssets().getAtlas().at(String("x1_btn"));
}
