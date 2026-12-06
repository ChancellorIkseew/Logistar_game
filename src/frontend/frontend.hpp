#pragma once
#include <cstdint>

class Engine;
class Level;

namespace frontend {
    void drawCheckboxPanel(Level& level);
    void drawStarInfo(Level& level);
    void drawShipsPanel(Level& level);
    //
    void drawMenu(Engine& engine);
    void drawSettings(Engine& engine);
    void drawGameplay(Engine& engine);
    void drawControls(Engine& engine);
    void drawGraphics(Engine& engine);
    void drawAudio(Engine& engine);
    void drawGui(Engine& engine);
    void drawLang(Engine& engine);
    //
    void drawDebugPanel(Engine& engine);
    void update(Engine& engine);

    enum class Screen : uint8_t {
        none,
        menu,
        settings,
        gameplay,
        controls,
        graphics,
        audio,
        gui,
        lang,
    };

    void drawTopmost(Engine& engine);
    void open(Screen screen);
    void closeTopmost();
    void closeAll();
    Screen getTopmost();
    bool ownsMouse();
}
