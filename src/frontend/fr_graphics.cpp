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
    bool vSync;
    uint64_t fps;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.fullscreen = Settings::display.fullscreen;
    draft.cameraInertia = Settings::gameplay.cameraInertia;
    draft.fps = Settings::display.fps;
    draft.vSync = Settings::display.vSync;
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::display.fullscreen = draft.fullscreen;
    Settings::gameplay.cameraInertia = draft.cameraInertia;
    Settings::display.fps = draft.fps;
    Settings::display.vSync = draft.vSync;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawGraphics(Engine& engine, bool refresh) {
    static Draft draft;
    if (refresh) draft = loadDraft();

    constexpr pw::CheckboxProps CBX;
    constexpr pw::ButtonProps BTN{ .size = IntPoint(120, 30) };

    pw::CanvasProps canvas;
    canvas.size.x = BTN.size.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN.size.y + (CBX.size.y + canvas.margin) * 5 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::SliderProps slider;
    slider.size.x = canvas.size.x - canvas.padding * 2;
    slider.min = 15.f;
    slider.max = 240.f;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.fullscreen, tr("fullscreen"));
    pw::namedCheckbox(c, draft.cameraInertia, tr("camera inertia"));
    pw::namedCheckbox(c, draft.vSync, tr("V-Sync"));
    pw::label(c, fmt("fps: {}", draft.fps));
    pw::slider(c, draft.fps, slider);

    pw::Row row(c);
    if (pw::button(row, tr("Back"), BTN)) frontend::closeTopmost();
    if (pw::button(row, tr("Apply"), BTN)) applyDraft(draft, engine);
}
