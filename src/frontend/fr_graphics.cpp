#include "frontend.hpp"
//
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"
#include "engine/settings/settings.hpp"

struct Draft {
    bool fullscreen;
    bool cameraInertia;
    uint64_t fps;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.fullscreen = Settings::display.fullscreen;
    draft.cameraInertia = Settings::gameplay.cameraInertia;
    draft.fps = Settings::display.fps;
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::display.fullscreen = draft.fullscreen;
    Settings::gameplay.cameraInertia = draft.cameraInertia;
    Settings::display.fps = draft.fps;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawGraphics(Engine& engine) {
    static Draft draft;
    static bool draftValid = false;
    if (!draftValid) {
        draft = loadDraft();
        draftValid = true;
    }

    pw::ButtonProps btn;
    btn.size = IntPoint(200, 50);

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(btn.size, 4);
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    pw::checkbox(c, draft.fullscreen);
    pw::checkbox(c, draft.cameraInertia);
    pw::label(c, fmt("fps: {}", draft.fps));
    if (pw::button(c, tr("Back"), btn)) {
        draftValid = false;
        frontend::closeTopmost();
    }
    if (pw::button(c, tr("Apply"), btn)) applyDraft(draft, engine);
}
