#pragma once
#include <memory>
#include "player/camera.hpp"
#include "map.hpp"

class Assets;
class Engine;
class GUI;
class Renderer;
class Window;

class Level {
    std::unique_ptr<GUI> gui;
    Camera camera;
    Map map;
public:
    Level(Engine& engine);
    ~Level();
    //
    void update();
    void draw(Window& window, Renderer& renderer, Assets& assets);
    //
    GUI& getGUI() { return *gui; }
    Camera& getCamera() { return camera; }
    Map& getMap() { return map; }
};
