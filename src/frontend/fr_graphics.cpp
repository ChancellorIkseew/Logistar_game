#include "frontend.hpp"
//
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "level.hpp"
#include "localization/localization.hpp"
#include "settings/settings.hpp"

static void applyDraft(Settings::Display& draft, Engine& engine) {
    Settings::display = draft;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawGraphics(Engine& engine, bool refresh) {
    static Settings::Display draft;
    if (refresh) draft = Settings::display;

    constexpr pw::CheckboxProps CBX;
    constexpr pw::ButtonProps BTN{ .size = IntPoint(120, 30) };

    pw::CanvasProps canvas;
    canvas.size.x = BTN.size.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN.size.y + (CBX.size.y + canvas.margin) * 4 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::SliderProps slider;
    slider.size.x = canvas.fillW();
    slider.min = 15.f;
    slider.max = 240.f;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.fullscreen, tr("fullscreen"));
    pw::namedCheckbox(c, draft.vSync, tr("V-Sync"));
    pw::label(c, fmt("fps: {}", draft.fps));
    pw::slider(c, draft.fps, slider);

    pw::Row row(c);
    if (pw::button(row, tr("Back"), BTN)) frontend::closeTopmost();
    if (pw::button(row, tr("Apply"), BTN)) applyDraft(draft, engine);
}
