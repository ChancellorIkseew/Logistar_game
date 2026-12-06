#include "frontend.hpp"
//
#include "level.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

static std::optional<uint64_t> s_target;

void frontend::drawShipsPanel(Level& level) {
    const ShipSoA& ships = level.getShipSoa();
    pw::LabelProps lbl;
    lbl.size = IntPoint(120, 20);
    constexpr IntPoint BTN_SIZE(100, 20);

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(lbl.size, ships.count + 1);
    canvas.size.x += canvas.margin + BTN_SIZE.x;
    canvas.pos.y = (pw::global::windowSize.y - canvas.size.y) / 2;
    canvas.pos.x = pw::global::windowSize.x - canvas.size.x;

    pw::Canvas c(canvas);
    for (size_t i = 0; i < ships.count; ++i) {
        if (pw::button(c, ships.name[i].c_str()))
            s_target = ships.id[i];
    }

    pw::ButtonProps back;
    back.size = IntPoint(canvas.size.x - canvas.padding * 2, lbl.size.y);

    if (pw::button(c, tr("Deselect"), back)) {
        s_target.reset();
    }
}
