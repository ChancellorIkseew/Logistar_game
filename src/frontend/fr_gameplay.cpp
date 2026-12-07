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

void frontend::drawGameplay(Engine& engine) {
    static Draft draft;
    static bool draftValid = false;
    if (!draftValid) {
        draft = loadDraft();
        draftValid = true;
    }

    constexpr IntPoint BTN_SIZE(120, 30);
    pw::NamedCheckboxProps cbx;

    pw::CanvasProps canvas;
    canvas.size.x = BTN_SIZE.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN_SIZE.y + (cbx.size.y + canvas.margin) * 3 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.pauseInBackground, tr("pause in background"), cbx);
    pw::namedCheckbox(c, draft.pauseOnWorldOpen, tr("pause on world open"), cbx);
    pw::namedCheckbox(c, draft.absoluteCoords, tr("use absolute coords"), cbx);

    pw::ButtonProps back;
    back.size = BTN_SIZE;

    pw::ButtonProps apply;
    apply.size = BTN_SIZE;
    apply.pos = c.getCursor();
    apply.pos.x += BTN_SIZE.x + canvas.margin;

    if (pw::button(c, tr("Back"), back)) {
        draftValid = false;
        frontend::closeTopmost();
    }
    if (pw::button(c, tr("Apply"), apply)) applyDraft(draft, engine);
}
