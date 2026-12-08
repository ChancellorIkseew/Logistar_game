#include "level.hpp"
//
#include "coord_grid.hpp"
#include "engine/assets/assets.hpp"
#include "engine/render/renderer.hpp"
#include "engine/settings/settings.hpp"
#include "engine/window/window.hpp"
#include "engine/window/input/bindnames.hpp"
#include "game/galaxy_generator.hpp"
#include "game/hspace_moving.hpp"
#include "game/transit.hpp"
#include "frontend/frontend.hpp"
#include "frontend/localization/localization.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "GUI" class in hpp.
Level::~Level() = default;
Level::Level(Engine& engine) : camera(Map::MAP_SIZE) {
    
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
    camera.teleport(FloatPoint(1000.f, 1000.f));
}

void Level::update() {
    moveShipsInHSpace(shipSoa.hsd, hsGrid);
}

void Level::draw(Window& window, Renderer& renderer, Assets& assets) {
    if (!frontend::ownsMouse())
        camera.move(window.getInput());
    camera.update(mh::toFloat(window.getSize()), window.getRealFrameDelayNs(), Settings::gameplay.cameraInertia);
    renderer.setView(camera.getMapScale(), camera.getTranslation());
    //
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

    for (const auto& it : shipSoa.hsd) {
        renderer.drawRect(it.position, FloatPoint(10, 10), FloatPoint(5, 5), 0.f, 0x00'FF'00'FF);
    }

    /*
    renderer.setShaderProgram(*assets.getShaders().star);

    float normalizedTime = std::fmod(float(window.getTimeMs()) / 1000.f, 60.0f) / 60.0f;
    uint32_t alphaByte = static_cast<uint32_t>(normalizedTime * 255.0f);
    uint32_t packedColor = 0xFF'FF'FF'00 | alphaByte;

    renderer.draw(TextureRect(0.f, 0.f, 1.f, 1.f), PixelCoord(0.f, 0.f), PixelCoord(200.f, 200.f), PixelCoord(100.f, 100.f),
        0.f, packedColor);
    */
    renderer.setShaderProgram(*assets.getShaders().ui);
    renderer.setView(1.f, FloatPoint(0.f, 0.f));
    if (showCoordGrid)
        drawCoordGrid(renderer, camera);

    const Input& input = window.getInput();
    if (input.jactive(RMB)) {
        HSpaceData hsd{ .hdPower = 128, .position = Map::MAP_CENTER };
        std::string_view str = fmt("ship_{}", shipSoa.count);
        String name(str.data(), str.size());
        shipSoa.add(name, hsd);
    }

    if (input.jactive(LMB) && !shipSoa.hsd.empty()) {
        auto& hsd = shipSoa.hsd.back();
        const Star* starA = map.findNearestStar(hsd.position);
        const Star* starB = map.findNearestStar(camera.fromScreenToMap(input.getMouseCoord()));
        if (starA && starB) {
            
            const auto result = transit::computePathTransital(hsGrid, starA->pos, starB->pos, hsd.hdPower);
            if (result.transital) {
                const uint16_t index = map.getStarAbsoluteIndex(*starB);
                jumpTo(hsd, *starB, index);
                logger.attention("time mt: {}", result.travelTicks);
            }
        }
    }

    if (input.jactive(Show_debug_info))
        showHSpaceGrid = !showHSpaceGrid;

    frontend::drawStarInfo(*this);
    frontend::drawCheckboxPanel(*this);
    frontend::drawShipsPanel(*this);
}
