#include "frontend.hpp"
//
#include "engine.hpp"
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

struct Draft {
    bool fullscreen;
    bool cameraInertia;
    float fps;
    int vSyncMode;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.fullscreen = Settings::display.fullscreen;
    draft.cameraInertia = Settings::gameplay.cameraInertia;
    draft.fps = float(Settings::display.fps);
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::display.fullscreen = draft.fullscreen;
    Settings::gameplay.cameraInertia = draft.cameraInertia;
    Settings::display.fps = uint64_t(draft.fps);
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

    pw::SliderProps slider;
    slider.min = 15.f;
    slider.max = 240.f;

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(btn.size, 8);
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;
    const IntPoint OFFSET(canvas.margin + 16, 0);

    pw::Canvas c(canvas);
    pw::label(c, tr("fullscreen"), { .pos = c.getCursor() + OFFSET });
    pw::checkbox(c, draft.fullscreen);
    pw::label(c, tr("camera inertia"), { .pos = c.getCursor() + OFFSET });
    pw::checkbox(c, draft.cameraInertia);
    pw::slider(c, draft.fps, slider);
    pw::label(c, fmt("fps: {}", int(draft.fps)));

    bool off = false, synchronized = false, adaptive = false;
    switch (draft.vSyncMode) {
    case 0: off = true; break;
    case 1: synchronized = true; break;
    case -1: adaptive = true; break;
    }

    pw::label(c, tr("V-Sync mode"));
    if (pw::checkbox(c, off)) draft.vSyncMode = 0;
    if (pw::checkbox(c, synchronized)) draft.vSyncMode = 1;
    if (pw::checkbox(c, adaptive)) draft.vSyncMode = -1;

    if (pw::button(c, tr("Back"), btn)) {
        draftValid = false;
        frontend::closeTopmost();
    }
    if (pw::button(c, tr("Apply"), btn)) applyDraft(draft, engine);
}
