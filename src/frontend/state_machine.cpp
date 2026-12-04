#include "frontend.hpp"
//
#include "engine.hpp"
#include "engine/custom_stl/inplace_vector.hpp"
#include "engine/window/input/bindnames.hpp"

namespace fr = frontend;
static InplaceVector<fr::Screen, 8> s_stack;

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

    if (s_stack.empty()) return;
    switch (s_stack.back()) {
    case Screen::menu:     drawMenu(engine);     break;
    case Screen::settings: drawSettings(engine); break;
    //case Screen::gameplay: drawGameplay(engine); break;
    case Screen::controls: drawControls(engine); break;
    case Screen::graphics: drawGraphics(engine); break;
    //case Screen::audio:    drawAudio(engine);    break;
    //case Screen::gui:      drawGui(engine);      break;
    case Screen::lang:     drawLang(engine);     break;
    default: break;
    }
}
