#include "frontend.hpp"
//
#include <format>
#include "engine.hpp"
#include "engine/math/math.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "level.hpp"

static TextureRect x1_btn = {};

void frontend::drawCheckboxPanel(Level& level) {
    bool someFlag = false;

    pw::CanvasProps canvas;
    canvas.size = IntPoint(200, 200);
    canvas.pos = IntPoint(0, pw::global::windowSize.y - canvas.size.y);

    pw::Canvas c(canvas);
    pw::iconCheckbox(c, level.showHSpaceGrid, x1_btn);
    pw::checkbox(c, someFlag);
    pw::icon(c, x1_btn);
    pw::iconButton(c, x1_btn);
    pw::button(c, "str", { .colorIdle = 0xFF'00'00'FF });
    pw::label(c, "str", { .color = 0xFF'00'00'FF });
}

void frontend::drawStarInfo(Level& level) {
    const FloatPoint mousePos = pw::global::input->getMouseCoord();
    const FloatPoint worldPos = level.getCamera().fromScreenToMap(mousePos);
    auto star = level.getMap().findNearestStar(worldPos);
    if (!star)
        return;

    pw::Canvas c({ .size = { 150, 120 }, .pos = mh::toInt(mousePos) });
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
