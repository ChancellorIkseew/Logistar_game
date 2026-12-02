#include "level.hpp"
//
#include "draw_grid.hpp"
#include "engine/assets/assets.hpp"
#include "engine/gui/menu_gui.hpp"
#include "engine/render/renderer.hpp"
#include "engine/window/window.hpp"
#include "engine/window/input/bindnames.hpp"
#include "game/galaxy_generator.hpp"
#include "game/hspace_moving.hpp"
#include "game/transit.hpp"
#include "frontend/frontend.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "GUI" class in hpp.
Level::~Level() = default;
Level::Level(Engine& engine) : gui(std::make_unique<MenuGUI>(engine)), camera(FloatPoint(2000.f, 2000.f)) {
    
    GalaxyConfig config;
    config.star_count = 12000;
    config.has_bar = true;
    config.arm_count = 4;
    config.arm_width = 35;

    uint32_t seed = 1337;
    std::vector<Star> galaxy = GalaxyGenerator::generate(seed, config);
    map.loadStars(galaxy);

    hsGrid.generate(map.allStars());
    hsGridVisual.emplace(hsGrid.toImage());
}

void Level::update() {
    moveShipsInHSpace(hsd, hsGrid);
}

void Level::draw(Window& window, Renderer& renderer, Assets& assets) {
    camera.moveByMouse(window.getInput());
    camera.scale(window.getInput());
    camera.update(FloatPoint(window.getSize().x, window.getSize().y));
    renderer.setView(camera.getMapScale(), camera.getTranslation());
    //
    if (showHSpaceGrid) {
        renderer.setShaderProgram(*assets.getShaders().uiOneChannel);
        renderer.draw(*hsGridVisual, FULL_UV_RECT, FloatPoint(0, 0),
            FloatPoint(2000, 2000), FloatPoint(1000, 1000), 0.f, 0xFF'FF'FF'FF);
    }

    renderer.setShaderProgram(*assets.getShaders().base);

    for (const auto& star : map.allStars()) {
        int size = 1;
        if (star.spectral_class == SpectralClass::Class_O) size = 3;
        else if (star.spectral_class == SpectralClass::Class_B) size = 2;
        FloatPoint pSize(size, size);
        renderer.drawRect(star.pos, pSize, pSize * 0.5f, 0.f, star.color);
    }

    for (const auto& it : hsd) {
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
    drawGrid(renderer, camera);
    gui->draw(renderer, assets.getAtlas());
    gui->callback();

    const Input& input = window.getInput();
    if (input.jactive(RMB))
        hsd.push_back(HSpaceData{ .hdPower = 2, .position = FloatPoint(0, 0) });

    if (input.jactive(LMB) && !hsd.empty()) {
        const Star* starA = map.findNearestStar(hsd.back().position);
        const Star* starB = map.findNearestStar(camera.fromScreenToMap(input.getMouseCoord()));
        if (starA && starB) {
            const auto result = transit::computePathTransital(hsGrid, *starA, *starB, 1);
            if (result.transital) {
                const uint16_t index = map.getStarAbsoluteIndex(*starB);
                jumpTo(hsd.back(), *starB, index);
            }
        }
    }

    if (input.jactive(Show_debug_info))
        showHSpaceGrid = !showHSpaceGrid;

    frontend::drawStarInfo(*this);
    frontend::drawCheckboxPanel(*this);
}
