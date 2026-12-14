#pragma once
#include <cstdint>

class Engine;
class Level;

namespace frontend {
    void drawCheckboxPanel(Level& level);
    void drawStarInfo(Level& level);
    void drawShipsPanel(Level& level);
    void drawShipBuilder(Level& level);
    //
    void drawMenu(Engine& engine);
    void drawSettings(Engine& engine);
    void drawControls(Engine& engine);
    void drawGameplay(Engine& engine, bool refresh);
    void drawGraphics(Engine& engine, bool refresh);
    void drawAudio(Engine& engine, bool refresh);
    void drawGui(Engine& engine, bool refresh);
    void drawLang(Engine& engine);
    //
    void drawDebugPanel(Engine& engine);
    void update(Engine& engine);

    enum class Screen : uint8_t {
        none,
        menu,
        settings,
        controls,
        gameplay,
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
