#include "engine/window/window.hpp"
#include "engine/render/shader_program.hpp"
#include "engine/render/atlas.hpp"
#include "player/camera.hpp"
#include "galaxy_generator.hpp"
#include "map.hpp"
#include "engine/window/input/controls.hpp"

void buildAtlas(Atlas& atlas, Renderer& renderer) {
    for (const auto& entry : fs::recursive_directory_iterator("res/images")) {
        if (entry.is_regular_file())
            atlas.addTexture(entry.path());
    }
    atlas.build(renderer);
}

int main() {
    MainWindow window("Logistar_demo", PixelCoord(720, 480));
    Renderer& renderer = window.getRenderer();
    ShaderProgram baseShader("res/shaders/vertex.glsl", "res/shaders/fragment_texturing.glsl", Pipeline());
    renderer.setShaderProgram(baseShader);
    Atlas atlas;
    buildAtlas(atlas, renderer);
    Controls::readBindings();

    GalaxyConfig config;
    config.star_count = 12000;
    config.has_bar = true;
    config.arm_count = 4;
    config.arm_width = 35;

    uint32_t seed = 1337;
    std::vector<StarHotData> galaxy = GalaxyGenerator::generate(seed, config);
    Map map;
    map.loadStars(galaxy);

    Camera camera(PixelCoord(2000.f, 2000.f));
    while (window.isOpen()) {
        window.pollEvents();
        window.clear();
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

        for (int i = 1; i < 20; ++i) {
            renderer.drawRect(PixelCoord(-1000.f + 100.f * static_cast<float>(i), -1000.f),
                PixelCoord(1.f, 2000.f), PixelCoord(0.f, 0.f), 0.f, 0xFF'FF'FF'FF);
        }

        for (int i = 1; i < 20; ++i) {
            renderer.drawRect(PixelCoord(-1000.f, -1000.f + 100.f * static_cast<float>(i)),
                PixelCoord(2000.f, 1.f), PixelCoord(0.f, 0.f), 0.f, 0xFF'FF'FF'FF);
        }

        window.render();
    }
}
