#pragma once
#include <memory>
#include "engine/assets/assets.hpp"
#include "engine/window/window.hpp"

class GUI;
class Level;

class Engine {
    MainWindow window;
    Assets assets;
    std::unique_ptr<Level> level;
public:
    Engine(const std::string& windowTitle, const PixelCoord windowSize);
    ~Engine();
    void run();
    //
    void closeGame() { window.close(); }
    MainWindow& getWindow() { return window; }
    Assets& getAssets() { return assets; }
    Level& getLevel() { return *level; }
    GUI& getGUI();
private:
    t1_disable_copy_and_move(Engine)
};
