#include "frontend.hpp"
//
#include "engine.hpp"
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

struct Draft {
    float master;
    float world;
    float ui;
    float music;
    bool toggleSound;
    bool muteInBackground;
};

static Draft loadDraft() {
    Draft draft = {};
    draft.master = float(Settings::audio.master);
    draft.world= float(Settings::audio.world);
    draft.ui = float(Settings::audio.ui);
    draft.music = float(Settings::audio.music);
    draft.toggleSound = Settings::audio.toggleSound;
    draft.muteInBackground = Settings::audio.muteInBackground;
    return draft;
}

static void applyDraft(Draft& draft, Engine& engine) {
    Settings::audio.master = uint8_t(draft.master);
    Settings::audio.world = uint8_t(draft.world);
    Settings::audio.ui = uint8_t(draft.ui);
    Settings::audio.music = uint8_t(draft.music);
    Settings::audio.toggleSound = draft.toggleSound;
    Settings::audio.muteInBackground = draft.muteInBackground;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawAudio(Engine& engine) {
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
    canvas.size.y = BTN_SIZE.y + (CBX.size.y + canvas.margin) * 10 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::SliderProps slider;
    slider.size.x = canvas.size.x - canvas.padding * 2;
    slider.min = 0.f;
    slider.max = 100.f;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.toggleSound, tr("toggle sound"));
    pw::namedCheckbox(c, draft.muteInBackground, tr("mute in background"));
    pw::label(c, tr("master: {}", int(draft.master)));
    pw::slider(c, draft.master, slider);
    pw::label(c, tr("world: {}", int(draft.world)));
    pw::slider(c, draft.world, slider);
    pw::label(c, tr("ui: {}", int(draft.ui)));
    pw::slider(c, draft.ui, slider);
    pw::label(c, tr("music: {}", int(draft.music)));
    pw::slider(c, draft.music, slider);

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
