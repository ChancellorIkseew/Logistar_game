#pragma once
#include <memory>
#include "engine/assets/assets.hpp"
#include "engine/window/window.hpp"
#include "engine/render/renderer.hpp"

class GUI;
class Level;

class Engine {
    std::unique_ptr<RenderContext> context;
    Window window;
    Renderer renderer;
    Assets assets;
    std::unique_ptr<Level> level;
public:
    Engine(const std::string_view windowTitle, const IntPoint windowSize);
    ~Engine();
    void run();
    //
    void closeGame() { window.close(); }
    Window& getWindow() { return window; }
    Renderer& getRenderer() { return renderer; }
    Assets& getAssets() { return assets; }
    Level& getLevel() { return *level; }
    GUI& getGUI();
private:
    t1_disable_copy_and_move(Engine)
};
