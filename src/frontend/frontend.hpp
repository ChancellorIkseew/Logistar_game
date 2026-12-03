#pragma once

class Engine;
class Level;

namespace frontend {
    void drawCheckboxPanel(Level& level);
    void drawStarInfo(Level& level);
    void drawMenu(Engine& engine);
    void drawSettings(Engine& engine);
    void drawDebugPanel(Engine& engine);
    void update(Engine& engine);
}
