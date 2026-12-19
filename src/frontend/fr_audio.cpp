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

    constexpr pw::CheckboxProps CBX;
    constexpr pw::ButtonProps BTN{ .size = IntPoint(120, 30) };

    pw::CanvasProps canvas;
    canvas.size.x = BTN.size.x * 2 + canvas.margin + canvas.padding * 2;
    canvas.size.y = BTN.size.y + (CBX.size.y + canvas.margin) * 10 + canvas.padding * 2;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::SliderProps slider;
    slider.size.x = canvas.size.x - canvas.padding * 2;
    slider.min = 0.f;
    slider.max = 100.f;

    pw::Canvas c(canvas);
    pw::namedCheckbox(c, draft.toggleSound, tr("toggle sound"));
    pw::namedCheckbox(c, draft.muteInBackground, tr("mute in background"));
    pw::label(c, tr("master: {}", draft.master));
    pw::slider(c, draft.master, slider);
    pw::label(c, tr("world: {}", draft.world));
    pw::slider(c, draft.world, slider);
    pw::label(c, tr("ui: {}", draft.ui));
    pw::slider(c, draft.ui, slider);
    pw::label(c, tr("music: {}", draft.music));
    pw::slider(c, draft.music, slider);

    pw::Row row(c);
    if (pw::button(row, tr("Back"), BTN)) frontend::closeTopmost();
    if (pw::button(row, tr("Apply"), BTN)) applyDraft(draft, engine);
}
