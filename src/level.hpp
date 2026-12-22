#pragma once
#include <memory>
#include <optional>
#include "engine/render/texture_2d.hpp"
#include "game/hspace_grid.hpp"
#include "game/map.hpp"
#include "game/path_graph.hpp"
#include "game/ship.hpp"
#include "player/camera.hpp"
#include "engine/render/font_atlas.hpp"

class Assets;
class Engine;
class Renderer;
class Window;

enum class CamMode : uint8_t { galaxy, system };

class Level {
    Camera galaxyCamera;
    Camera systemCamera;
    Map map;
    HSpaceGrid hsGrid;
    PathGraph pathGraph;
    PathGraph::SearchWorkspace ws;
    std::vector<PathGraph::StarId> pathFind;
    std::optional<Texture2D> hsGridVisual;
    std::optional<uint16_t> currentStar;
    CamMode camMode = CamMode::galaxy;
    ShipSoA shipSoa;
    FontAtlas fontAtlas;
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
    Camera& getCamera() { return galaxyCamera; }
    Map& getMap() { return map; }
    ShipSoA& getShipSoa() { return shipSoa; }
private:
    void drawGalaxy(Window& window, Renderer& renderer, Assets& assets);
    void drawStarSystem(Window& window, Renderer& renderer, Assets& assets);
};
