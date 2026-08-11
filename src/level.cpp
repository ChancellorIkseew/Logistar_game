#include "level.hpp"
//
#include "engine/assets/assets.hpp"
#include "engine/gui/menu_gui.hpp"
#include "engine/window/window.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "GUI" class in hpp.
Level::~Level() = default;
Level::Level(Engine& engine) : gui(std::make_unique<MenuGUI>(engine)), camera(PixelCoord(2000.f, 2000.f)) {
    
    GalaxyConfig config;
    config.star_count = 12000;
    config.has_bar = true;
    config.arm_count = 4;
    config.arm_width = 35;

    uint32_t seed = 1337;
    std::vector<StarHotData> galaxy = GalaxyGenerator::generate(seed, config);
    map.loadStars(galaxy);
}

void Level::update() {

}

static void drawGrid(Renderer& renderer, const Camera& camera) {
    constexpr uint32_t GRID_COLOR = 0xFF'FF'FF'FF;
    const float scale = camera.getMapScale();
    auto toScreen = [&camera](int x, int y) noexcept { return t1::floor(camera.fromMapToScreen(PixelCoord(x, y))); };

    for (int i = 1; i < 20; ++i) {
        renderer.drawRect(toScreen(-1000 + 100 * i, -1000), PixelCoord(1.f, 2000.f * scale), PixelCoord(0, 0), 0.f, GRID_COLOR);
    }

    for (int i = 1; i < 20; ++i) {
        renderer.drawRect(toScreen(-1000, -1000 + 100 * i), PixelCoord(2000.f * scale, 1.f), PixelCoord(0, 0), 0.f, GRID_COLOR);
    }
}

void Level::draw(MainWindow& window, Assets& assets) {
    Renderer& renderer = window.getRenderer();
    renderer.setShaderProgram(*assets.getShaders().baseShader);
    //
    camera.moveByMouse(window.getInput());
    camera.scale(window.getInput());
    camera.update(window.getSize());
    renderer.setView(camera.getMapScale(), camera.getTranslation());
    for (const auto& star : map.allStars()) {
        int size = 1;
        if (star.spectral_class == SpectralClass::Class_O) size = 3;
        else if (star.spectral_class == SpectralClass::Class_B) size = 2;
        PixelCoord pSize(size, size);
        renderer.drawRect(PixelCoord(star.x, star.y), pSize, pSize / 2.f, 0.f, star.color);
    }

    /*
    renderer.setShaderProgram(*assets.getShaders().starShader);

    float normalizedTime = std::fmod(float(window.getTimeMs()) / 1000.f, 60.0f) / 60.0f;
    uint32_t alphaByte = static_cast<uint32_t>(normalizedTime * 255.0f);
    uint32_t packedColor = 0xFF'FF'FF'00 | alphaByte;

    renderer.draw(TextureRect(0.f, 0.f, 1.f, 1.f), PixelCoord(0.f, 0.f), PixelCoord(200.f, 200.f), PixelCoord(100.f, 100.f),
        0.f, packedColor);
    */
    renderer.setShaderProgram(*assets.getShaders().uiShader);
    renderer.setView(1.f, PixelCoord(0.f, 0.f));
    drawGrid(renderer, camera);
    gui->callback();
    gui->draw(renderer, assets.getAtlas());
}
