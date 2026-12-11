#pragma once
#include <memory>
#include <optional>
#include "engine/render/texture_2d.hpp"
#include "game/hspace_grid.hpp"
#include "game/map.hpp"
#include "game/path_graph.hpp"
#include "game/ship.hpp"
#include "player/camera.hpp"

class Assets;
class Engine;
class Renderer;
class Window;

class Level {
    Camera camera;
    Map map;
    HSpaceGrid hsGrid;
    PathGraph pathGraph;
    PathGraph::SearchWorkspace ws;
    std::vector<PathGraph::StarId> pathFind;
    std::optional<Texture2D> hsGridVisual;
    ShipSoA shipSoa;
public:
    bool showHSpaceGrid = true;
    bool showCoordGrid = true;
    bool showHubs = false;
public:
    Level(Engine& engine);
    ~Level();
    //
    void update();
    void draw(Window& window, Renderer& renderer, Assets& assets);
    //
    Camera& getCamera() { return camera; }
    Map& getMap() { return map; }
    ShipSoA& getShipSoa() { return shipSoa; }
};
