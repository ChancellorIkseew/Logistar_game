#include "frontend.hpp"
//
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

struct Draft {
    bool customCursor;
    bool showConsole;
    bool showFPS;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.customCursor = Settings::gui.customCursor;
    draft.showConsole = Settings::gui.showConsole;
    draft.showFPS = Settings::gui.showFPS;
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::gui.customCursor = draft.customCursor;
    Settings::gui.showConsole = draft.showConsole;
    Settings::gui.showFPS = draft.showFPS;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawGui(Engine& engine) {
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
    pw::namedCheckbox(c, draft.customCursor, tr("custom cursor"), cbx);
    pw::namedCheckbox(c, draft.showConsole, tr("show console"), cbx);
    pw::namedCheckbox(c, draft.showFPS, tr("show FPS"), cbx);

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
