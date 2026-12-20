#include "frontend.hpp"
//
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

static void applyDraft(Settings::GUI& draft, Engine& engine) {
    Settings::gui = draft;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawGui(Engine& engine, bool refresh) {
    static Settings::GUI draft;
    if (refresh) draft = Settings::gui;

    constexpr pw::NamedCheckboxProps CBX;
    constexpr pw::ButtonProps BTN{ .size = IntPoint(120, 30) };

    pw::CanvasProps canvas;
    canvas.size.x = BTN.size.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN.size.y + (CBX.size.y + canvas.margin) * 5 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::SliderProps slider;
    slider.size.x = 80;
    slider.min = 1.f;
    slider.max = 4.f;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.customCursor, tr("custom cursor"));
    pw::namedCheckbox(c, draft.showConsole, tr("show console"));
    pw::namedCheckbox(c, draft.showFPS, tr("show FPS"));
    pw::label(c, tr("GUI scale: {}", draft.scale));
    pw::slider(c, draft.scale, slider);

    pw::Row row(c);
    if (pw::button(row, tr("Back"), BTN)) frontend::closeTopmost();
    if (pw::button(row, tr("Apply"), BTN)) applyDraft(draft, engine);
}
