#include "frontend.hpp"
//
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

void frontend::drawMenu(Engine& engine) {
    pw::ButtonProps btn;
    btn.size = IntPoint(200, 50);

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(btn.size, 3);
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    if (pw::button(c, tr("Back"), btn)) closeTopmost();
    if (pw::button(c, tr("Settings"), btn)) open(Screen::settings);
    if (pw::button(c, tr("Exit game"), btn)) engine.getWindow().close();
}

void frontend::drawSettings(Engine& engine) {
    pw::ButtonProps btn;
    btn.size = IntPoint(200, 50);

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(btn.size, 7);
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    if (pw::button(c, tr("Back"), btn)) closeTopmost();
    if (pw::button(c, tr("Gameplay"), btn)) open(Screen::gameplay);
    if (pw::button(c, tr("Controls"), btn)) open(Screen::controls);
    if (pw::button(c, tr("Graphics"), btn)) open(Screen::graphics);
    if (pw::button(c, tr("Audio"), btn)) open(Screen::audio);
    if (pw::button(c, tr("GUI"), btn)) open(Screen::gui);
    if (pw::button(c, tr("Language"), btn)) open(Screen::lang);
}
