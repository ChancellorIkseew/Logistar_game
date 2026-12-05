#include "frontend.hpp"
//
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"
#include "engine/window/input/controls.hpp"

static constexpr int64_t INPUT_RELOAD_MS = 160;
static uint64_t s_inputReloadMs = INPUT_RELOAD_MS;
static std::string_view s_target;

static void rebind(const Input& input, uint64_t deltaTime) {
    if (s_inputReloadMs > 0) {
        s_inputReloadMs -= deltaTime;
        return;
    }
    if (s_target.empty())
        return;
    const std::optional<Binding> newKey = input.getLastKeyPressed();
    if (newKey) {
        Controls::rebind(std::string(s_target), *newKey);
        s_target = "";
        s_inputReloadMs = INPUT_RELOAD_MS;
    }
}

void frontend::drawControls(Engine& engine) {
    pw::LabelProps lbl;
    lbl.size = IntPoint(120, 20);
    constexpr IntPoint BTN_SIZE(100, 20);
    const int bindCount = Controls::countChangableBindings();

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(lbl.size, bindCount + 1);
    canvas.size.x += canvas.margin + BTN_SIZE.x;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    for (const auto& [bindname, binding] : Controls::getBindings()) {
        if (!binding.changable) continue;
        
        pw::ButtonProps btn;
        btn.size = BTN_SIZE;
        btn.pos = c.getCursor() + IntPoint(lbl.size.x + canvas.margin, 0);
        if (bindname == s_target) {
            btn.colorIdle = pw::cl::CHECKED;
            btn.colorHover = pw::cl::CHECKED;
        }

        pw::label(c, bindname, lbl);
        if (pw::button(c, fmt("[{}]", Controls::getKeyName(binding)), btn)) {
            s_target = bindname;
            s_inputReloadMs = INPUT_RELOAD_MS;
        }
    }

    pw::ButtonProps back;
    back.size = IntPoint(canvas.size.x - canvas.padding * 2, lbl.size.y);

    if (pw::button(c, tr("Back"), back)) {
        Controls::writeBindings();
        s_target = "";
        s_inputReloadMs = INPUT_RELOAD_MS;
        frontend::closeTopmost();
    }

    const Window& window = engine.getWindow();
    rebind(window.getInput(), window.getRealFrameDelayMs());
}
