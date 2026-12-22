#include "level.hpp"
//
#include "coord_grid.hpp"
#include "draw_line.hpp"
#include "engine.hpp"
#include "engine/assets/assets.hpp"
#include "engine/debug/logger.hpp"
#include "engine/window/input/bindnames.hpp"
#include "frontend/frontend.hpp"
#include "frontend/localization/localization.hpp"
#include "game/galaxy_generator.hpp"
#include "game/hspace_moving.hpp"
#include "game/rspace_moving.hpp"
#include "game/transit.hpp"
#include "settings/settings.hpp"

static debug::Logger logger("level");

// Constuctor and destructor in cpp are needed for forward declaraton "GUI" class in hpp.
Level::~Level() = default;
Level::Level(Engine& engine) : galaxyCamera(Map::MAP_SIZE), systemCamera(Map::MAP_SIZE),
fontAtlas(buildFontAtlas("res/fonts/JetBrainsMono-ExtraBold.ttf", 16.f, 1024)) {
    
    GalaxyConfig config;
    config.galaxy_radius_ly = 985.f;
    config.star_count = 12000;
    config.has_bar = true;
    config.arm_count = 4;
    config.arm_width = 35;

    uint32_t seed = 1337;
    map.loadStars(galaxy_generator::generate(seed, config, Map::MAP_CENTER));

    hsGrid.generate(map.allStars());
    hsGridVisual.emplace(hsGrid.toImage());
    
    uint64_t startTime = engine.getWindow().getTimeMs();
    pathGraph.build(map, hsGrid);
    pathGraph.prepareWorkspace(ws);
    galaxyCamera.teleport(Map::MAP_CENTER);
    uint64_t time = engine.getWindow().getTimeMs() - startTime;
    logger.attention("Time used: {}", time);
}

void Level::update() {
    moveShipsInHSpace(shipSoa.hsd, hsGrid);
}

static void drawTrace(Renderer& renderer, const Map& map, std::span<const PathGraph::StarId> trace) {
    if (trace.empty()) return;
    for (int i = 1; i < trace.size(); ++i) {
        const Star& prev = map.getStarByIndex(trace[i - 1]);
        const Star& cur = map.getStarByIndex(trace[i]);
        drawLine(renderer, prev.pos, cur.pos, 1.2f, 0x00'00'FF'FF);
    }

}

void Level::draw(Window& window, Renderer& renderer, Assets& assets) {
    if (window.getInput().jactive(Rotate_building)) {
        if (camMode == CamMode::system) {
            currentStar = std::nullopt;
            camMode = CamMode::galaxy;
        }
        else {
            const Star* star = map.findNearestStar(galaxyCamera.fromScreenToMap(window.getInput().getMouseCoord()));
            if (star) {
                currentStar = map.getStarAbsoluteIndex(*star);
                camMode = CamMode::system;
            }
        }
    }

    if (camMode == CamMode::system) drawStarSystem(window, renderer, assets);
    else                            drawGalaxy(window, renderer, assets);

    frontend::drawStarInfo(*this);
    frontend::drawCheckboxPanel(*this);
    frontend::drawShipsPanel(*this);
    frontend::drawShipBuilder(*this);
}

void Level::drawGalaxy(Window& window, Renderer& renderer, Assets& assets) {
    if (!frontend::ownsMouse())
        galaxyCamera.move(window.getInput());
    galaxyCamera.update(mh::toFloat(window.getSize()), window.getRealFrameDelayNs(), Settings::gameplay.cameraInertia);
    renderer.setView(galaxyCamera.getMapScale(), galaxyCamera.getTranslation());
    if (showHSpaceGrid) {
        renderer.setShaderProgram(*assets.getShaders().uiOneChannel);
        renderer.draw(*hsGridVisual, FULL_UV_RECT, FloatPoint(0, 0),
            Map::MAP_SIZE, FloatPoint(0, 0), 0.f, 0xFF'FF'FF'FF);
    }

    renderer.setShaderProgram(*assets.getShaders().base);

    for (const auto& star : map.allStars()) {
        int size = 1;
        if (star.spectral_class == SpectralClass::galaxy_center) size = 4;
        if (star.spectral_class == SpectralClass::class_O) size = 3;
        else if (star.spectral_class == SpectralClass::class_B) size = 2;
        FloatPoint pSize(size, size);
        renderer.drawRect(star.pos, pSize, pSize * 0.5f, 0.f, star.color);
    }

    constexpr uint8_t HDP = 4;
    //if (showHubs)
        //drawFactionHlanes(renderer, map, hlanes, navLayer);
    drawTrace(renderer, map, pathFind);
    const Input& input = window.getInput();
    if (!shipSoa.hsd.empty()) {
        auto& hsd = shipSoa.hsd.back();
        const Star* starA = map.findNearestStar(hsd.pos);
        const Star* starB = map.findNearestStar(galaxyCamera.fromScreenToMap(input.getMouseCoord()));
        if (starA && starB) {
            const auto result = transit::computePathTransital(hsGrid, starA->pos, starB->pos, hsd.hdPower);
            const uint32_t color = result.transital ? 0x00'FF'00'FF : 0xFF'00'00'FF;
            drawLine(renderer, hsd.pos, starB->pos, 1.2f, color);
            if (input.jactive(LMB)) {
                const auto result = transit::computePathTransital(hsGrid, starA->pos, starB->pos, hsd.hdPower);
                if (result.transital) {
                    const uint16_t index = map.getStarAbsoluteIndex(*starB);
                    jumpTo(hsd, *starB, index);
                    //logger.attention("time mt: {}", result.travelTicks);
                }
                uint64_t startTime = window.getTimeNs();
                PathGraph::Query q;
                q.start = map.getStarAbsoluteIndex(*starA);
                q.goal = map.getStarAbsoluteIndex(*starB);
                q.hdPower = hsd.hdPower;
                pathGraph.findPath(hsGrid, q, pathFind, ws);
                uint64_t time = window.getTimeNs() - startTime;
                logger.attention("Time to find used: {}", time);
                logger.attention("Find: {}", !pathFind.empty());
                logger.attention("Path size: {}", pathFind.size());
            }
        }
    }

    for (const auto& it : shipSoa.hsd) {
        renderer.drawRect(it.pos, FloatPoint(10, 10), FloatPoint(5, 5), 0.f, 0x00'FF'00'FF);
    }

    renderer.setShaderProgram(*assets.getShaders().ui);
    renderer.setView(1.f, FloatPoint(0.f, 0.f));
    if (showCoordGrid)
        drawCoordGrid(renderer, galaxyCamera, Map::MAP_SIZE.x, Map::CHUNK_SIZE_LIGHT_YEARS, Map::GRID_SIZE.x);

    //const Input& input = window.getInput();
    if (input.jactive(RMB)) {
        HSpaceData hsd{ .hdPower = HDP, .pos = Map::MAP_CENTER };
        std::string_view str = fmt("ship_{}", shipSoa.count);
        String name(str.data(), str.size());
        shipSoa.add(name, hsd);
    }
}

static void drawRange(Renderer& renderer, FloatPoint center, float range) {
    constexpr FloatPoint CELL_SIZE(20.f, 3.f);
    constexpr float MAX_OFFSET = 8.f, CELL = 20.f;
    const float perimeter = mh::PI * range * 2.f;
    const int cellsCount = mh::max(1, int(perimeter / (CELL + MAX_OFFSET)));
    const float angleStep = mh::PI * 2 / float(cellsCount);
    for (int i = 0; i < cellsCount; ++i) {
        const float angle = float(i) * angleStep;
        const FloatPoint origin(CELL_SIZE.x / 2.0f, CELL_SIZE.y / 2.0f - range);
        renderer.drawRect(center, CELL_SIZE, origin, angle, 0x84'34'34'FF);
    }
}

void Level::drawStarSystem(Window& window, Renderer& renderer, Assets& assets) {
    if (!frontend::ownsMouse())
        systemCamera.move(window.getInput());
    systemCamera.update(mh::toFloat(window.getSize()), window.getRealFrameDelayNs(), Settings::gameplay.cameraInertia);
    renderer.setView(systemCamera.getMapScale(), systemCamera.getTranslation());
    renderer.setShaderProgram(*assets.getShaders().base);
    const Star& star = map.getStarByIndex(*currentStar);
    //
    int size = 10;
    if (star.spectral_class == SpectralClass::galaxy_center) size = 40;
    if (star.spectral_class == SpectralClass::class_O) size = 30;
    else if (star.spectral_class == SpectralClass::class_B) size = 20;
    FloatPoint pSize(size, size);
    renderer.drawRect(FloatPoint(), pSize, pSize * 0.5f, 0.f, star.color);
    //
    const float innerRadius = rspace::systemRadius(star);
    const float outerRadius = innerRadius * rspace::JUMP_RING_OUTER_FACTOR;
    drawRange(renderer, FloatPoint(), innerRadius);
    drawRange(renderer, FloatPoint(), outerRadius);
    //
    for (const auto& rsd : shipSoa.rsd) {
        if (rsd.inRSpace && rsd.currentStar == *currentStar)
            renderer.drawRect(rsd.localPos, FloatPoint(10, 10), FloatPoint(5, 5), 0.f, 0x00'FF'00'FF);
    }
    
    renderer.setView(1.f, FloatPoint(0.f, 0.f));
    renderer.setShaderProgram(*assets.getShaders().vectorFont);
    renderer.draw(fontAtlas.texture, FULL_UV_RECT, FloatPoint(), FloatPoint(1024, 1024), FloatPoint(), 0.f, 0xFF'FF'FF'FF);
    renderer.setShaderProgram(*assets.getShaders().ui);
}
