#include "frontend.hpp"
//
#include "engine.hpp"
#include "engine/settings/settings.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"

static void applyDraft(Settings::Audio_& draft, Engine& engine) {
    Settings::audio = draft;
    Settings::applySettings(engine);
    Settings::writeSettings();
}

void frontend::drawAudio(Engine& engine, bool refresh) {
    static Settings::Audio_ draft;
    if (refresh) draft = Settings::audio;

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

    if (pw::button(c, tr("Back"), back)) frontend::closeTopmost();
    if (pw::button(c, tr("Apply"), apply)) applyDraft(draft, engine);
}
