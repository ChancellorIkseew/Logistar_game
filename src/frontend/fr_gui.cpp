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

void frontend::drawGui(Engine& engine, bool refresh) {
    static Draft draft;
    if (refresh) draft = loadDraft();

    constexpr pw::NamedCheckboxProps CBX;
    constexpr pw::ButtonProps BTN{ .size = IntPoint(120, 30) };

    pw::CanvasProps canvas;
    canvas.size.x = BTN.size.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN.size.y + (CBX.size.y + canvas.margin) * 3 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.customCursor, tr("custom cursor"));
    pw::namedCheckbox(c, draft.showConsole, tr("show console"));
    pw::namedCheckbox(c, draft.showFPS, tr("show FPS"));

    pw::Row row(c);
    if (pw::button(row, tr("Back"), BTN)) frontend::closeTopmost();
    if (pw::button(row, tr("Apply"), BTN)) applyDraft(draft, engine);
}
