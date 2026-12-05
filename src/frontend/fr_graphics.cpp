#include "frontend.hpp"
//
#include "engine.hpp"
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "level.hpp"
#include "localization/localization.hpp"

struct Draft {
    bool fullscreen;
    bool cameraInertia;
    float fps;
    bool vSync;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.fullscreen = Settings::display.fullscreen;
    draft.cameraInertia = Settings::gameplay.cameraInertia;
    draft.fps = float(Settings::display.fps);
    draft.vSync = Settings::display.vSync;
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::display.fullscreen = draft.fullscreen;
    Settings::gameplay.cameraInertia = draft.cameraInertia;
    Settings::display.fps = uint64_t(draft.fps);
    Settings::display.vSync = draft.vSync;
    engine.getLevel().getCamera().toggleInertia(draft.cameraInertia);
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

    constexpr IntPoint BTN_SIZE(120, 30);
    constexpr pw::CheckboxProps CBX;

    pw::CanvasProps canvas;
    canvas.size.x = BTN_SIZE.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN_SIZE.y + (CBX.size.y + canvas.margin) * 5 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::SliderProps slider;
    slider.size.x = canvas.size.x - canvas.padding * 2;
    slider.min = 15.f;
    slider.max = 240.f;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.fullscreen, tr("fullscreen"));
    pw::namedCheckbox(c, draft.cameraInertia, tr("camera inertia"));
    pw::namedCheckbox(c, draft.vSync, tr("V-Sync"));
    pw::label(c, fmt("fps: {}", int(draft.fps)));
    pw::slider(c, draft.fps, slider);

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
