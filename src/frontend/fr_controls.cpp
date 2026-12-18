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
    constexpr pw::LabelProps LBL{ .size = IntPoint(120, 20) };
    constexpr pw::ButtonProps BTN{ .size = IntPoint(100, 20) };
    const int bindCount = Controls::countChangableBindings();

    pw::CanvasProps canvas;
    canvas.size = canvas.sizeFromSameWidgets(LBL.size, bindCount + 1);
    canvas.size.x += canvas.margin + BTN.size.x;
    canvas.pos = (pw::global::windowSize - canvas.size) / 2;

    pw::Canvas c(canvas);
    for (const auto& [bindname, binding] : Controls::getBindings()) {
        if (!binding.changable) continue;
        pw::Row row(c);
        pw::label(row, bindname, LBL);
        const bool checked = bindname == s_target;
        if (pw::button(row, fmt("[{}]", Controls::getKeyName(binding)), BTN, checked)) {
            s_target = bindname;
            s_inputReloadMs = INPUT_RELOAD_MS;
        }
    }

    pw::ButtonProps back;
    back.size = IntPoint(canvas.size.x - canvas.padding * 2, LBL.size.y);

    if (pw::button(c, tr("Back"), back)) {
        Controls::writeBindings();
        s_target = "";
        s_inputReloadMs = INPUT_RELOAD_MS;
        frontend::closeTopmost();
    }

    const Window& window = engine.getWindow();
    rebind(window.getInput(), window.getRealFrameDelayMs());
}
