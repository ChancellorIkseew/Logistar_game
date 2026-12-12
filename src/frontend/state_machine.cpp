#include "frontend.hpp"
//
#include "engine.hpp"
#include "engine/custom_stl/inplace_vector.hpp"
#include "engine/window/input/bindnames.hpp"

namespace fr = frontend;
static InplaceVector<fr::Screen, 8> s_stack;
static size_t s_stackSize = 0;

void fr::open(Screen screen) {
    if (!s_stack.full()) s_stack.push_back(screen);
}
fr::Screen fr::getTopmost() {
    return s_stack.empty() ? fr::Screen::none : s_stack.back();
}
void fr::closeTopmost() {
    if (!s_stack.empty()) s_stack.pop_back();
}
void fr::closeAll() {
    s_stack.clear();
}
bool fr::ownsMouse() {
    return !s_stack.empty();
}

void fr::drawTopmost(Engine& engine) {
    if (engine.getWindow().getInput().jactive(Escape)) {
        if (s_stack.empty()) open(Screen::menu);
        else                 closeTopmost();
    }

    const bool refresh = s_stack.size() > s_stackSize;
    s_stackSize = s_stack.size();

    if (s_stack.empty()) return;
    switch (s_stack.back()) {
        using S = Screen;
    case S::menu:     drawMenu(engine); break;
    case S::settings: drawSettings(engine); break;
    case S::controls: drawControls(engine); break;
    case S::gameplay: drawGameplay(engine, refresh); break;
    case S::graphics: drawGraphics(engine, refresh); break;
    case S::audio:    drawAudio(engine, refresh); break;
    case S::gui:      drawGui(engine, refresh); break;
    case S::lang:     drawLang(engine); break;
    default: break;
    }
}
