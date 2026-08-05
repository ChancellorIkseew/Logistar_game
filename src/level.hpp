#pragma once
#include <memory>
#include "player/camera.hpp"
#include "map.hpp"

class Assets;
class Engine;
class GUI;
class MainWindow;

class Level {
    std::unique_ptr<GUI> gui;
    Camera camera;
    Map map;
public:
    Level(Engine& engine);
    ~Level();
    //
    void update();
    void draw(MainWindow& window, Assets& assets);
    //
    GUI& getGUI() { return *gui; }
    Camera& getCamera() { return camera; }
    Map& getMap() { return map; }
};
