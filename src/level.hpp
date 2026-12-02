#pragma once
#include <memory>
#include <optional>
#include "engine/render/texture_2d.hpp"
#include "game/hspace_grid.hpp"
#include "game/map.hpp"
#include "game/ship.hpp"
#include "player/camera.hpp"

class Assets;
class Engine;
class GUI;
class Renderer;
class Window;

class Level {
    std::unique_ptr<GUI> gui;
    Camera camera;
    Map map;
    HSpaceGrid hsGrid;
    std::optional<Texture2D> hsGridVisual;
    std::vector<HSpaceData> hsd;
public:
    bool showHSpaceGrid = true;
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
