#include "frontend.hpp"
//
#include "engine.hpp"
#include "gui/common.hpp"
#include "gui/global.hpp"
#include "localization/localization.hpp"
#include "engine/window/input/controls.hpp"

static constexpr int64_t INPUT_RELOAD_MS = 160U;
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
    const auto& bindings = Controls::getBindings();
    int bindCount = 0;
    for (const auto& [_, binding] : bindings) {
        if (binding.changable) ++bindCount;
    }

    pw::LabelProps lbl;
    lbl.size = IntPoint(120, 20);

    pw::ButtonProps btn;
    btn.size = IntPoint(100, 20);

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(lbl.size, bindCount);
    canvas.size.x += canvas.margin + btn.size.x;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    for (const auto& [bindname, binding] : bindings) {
        if (!binding.changable) continue;
        btn.pos = c.getCursor() + IntPoint(lbl.size.x + canvas.margin, 0);
        pw::label(c, bindname);

        if (bindname == s_target) {
            btn.colorIdle = pw::cl::CHECKED;
            btn.colorHover = pw::cl::CHECKED;
        }
        else {
            btn.colorIdle = pw::cl::IDLE;
            btn.colorHover = pw::cl::HOVER;
        }

        if (pw::button(c, Controls::getKeyName(bindname), btn)) {
            s_target = bindname;
            s_inputReloadMs = INPUT_RELOAD_MS;
        }
    }

    pw::ButtonProps back;
    back.size = lbl.size;;

    if (pw::button(c, tr("Back"), back)) {
        s_target = "";
        s_inputReloadMs = INPUT_RELOAD_MS;
        frontend::closeTopmost();
    }

    const Window& window = engine.getWindow();
    rebind(window.getInput(), window.getRealFrameDelayMs());
}
