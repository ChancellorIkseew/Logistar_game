#include "frontend.hpp"
//
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

struct Draft {
    bool pauseInBackground;
    bool pauseOnWorldOpen;
    bool absoluteCoords;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.pauseInBackground = Settings::gameplay.pauseInBackground;
    draft.pauseOnWorldOpen = Settings::gameplay.pauseOnWorldOpen;
    draft.absoluteCoords = Settings::gameplay.absoluteCoords;
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::gameplay.pauseInBackground = draft.pauseInBackground;
    Settings::gameplay.pauseOnWorldOpen = draft.pauseOnWorldOpen;
    Settings::gameplay.absoluteCoords = draft.absoluteCoords;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawGameplay(Engine& engine, bool refresh) {
    static Draft draft;
    if (refresh) draft = loadDraft();

    constexpr pw::NamedCheckboxProps CBX;
    constexpr pw::ButtonProps BTN{ .size = IntPoint(120, 30) };

    pw::CanvasProps canvas;
    canvas.size.x = BTN.size.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN.size.y + (CBX.size.y + canvas.margin) * 3 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.pauseInBackground, tr("pause in background"));
    pw::namedCheckbox(c, draft.pauseOnWorldOpen, tr("pause on world open"));
    pw::namedCheckbox(c, draft.absoluteCoords, tr("use absolute coords"));

    pw::Row row(c);
    if (pw::button(row, tr("Back"), BTN)) frontend::closeTopmost();
    if (pw::button(row, tr("Apply"), BTN)) applyDraft(draft, engine);
}
