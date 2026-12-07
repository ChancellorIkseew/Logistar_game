#include "frontend.hpp"
//
#include <format>
#include "engine.hpp"
#include "engine/math/math.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "level.hpp"
#include "localization/localization.hpp"

static TextureRect x1_btn = {};

void frontend::drawCheckboxPanel(Level& level) {
    bool someFlag = false;

    pw::CanvasProps canvas;
    canvas.layout = pw::Layout::hotizontal;
    canvas.size = canvas.sizeFromSameWidgets(IntPoint(16, 16), 5);
    canvas.pos = IntPoint(0, pw::global::windowSize.y - canvas.size.y);

    pw::Canvas c(canvas);
    pw::iconCheckbox(c, level.showHSpaceGrid, x1_btn);
    pw::checkbox(c, level.showCoordGrid);
    pw::checkbox(c, someFlag);
    pw::checkbox(c, someFlag);
}

void frontend::drawStarInfo(Level& level) {
    if (frontend::ownsMouse())
        return;

    const FloatPoint mousePos = pw::global::input->getMouseCoord();
    const FloatPoint worldPos = level.getCamera().fromScreenToMap(mousePos);
    auto star = level.getMap().findNearestStar(worldPos);
    if (!star/* || !mh::areCloserCircle(star->pos, worldPos, 5.f)*/)
        return;

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(IntPoint(130, 16), 4);
    canvas.pos = mh::toInt(mousePos);

    pw::Canvas c(canvas);
    pw::label(c, tr("X:    {}", star->pos.x));
    pw::label(c, tr("Y:    {}", star->pos.y));
    pw::label(c, tr("Mass: {}", star->mass));
    pw::label(c, tr("Name: {}{}-{}", char('A' + char((star->pos.x + 1000.f) / 100.f)),
        int((star->pos.y + 1000.f) / 100.f), star->index_in_chunk + 1));
}

void frontend::update(Engine& engine) {
    pw::global::update(engine);
    x1_btn = engine.getAssets().getAtlas().at(String("x1_btn"));
}
