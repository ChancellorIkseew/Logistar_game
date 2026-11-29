#include "engine.hpp"
//
#include "engine/io/folders.hpp"
#include "engine/settings/settings.hpp"
#include "engine/window/opengl460_context.hpp"
#include "level.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "Level" class in hpp.
Engine::Engine(const std::string_view windowTitle, const PixelCoord windowSize) :
    context(std::make_unique<OpenGL460Context>()),
    window(windowTitle, *context, windowSize), renderer(windowSize) { }
Engine::~Engine() = default;

GUI& Engine::getGUI() { return level->getGUI(); }

void Engine::run() {
    assets.load(renderer);
    level = std::make_unique<Level>(*this);

    while (window.isOpen()) {
        window.pollEvents();
        if (window.justResized()) {
            auto size = window.getSize();
            renderer.resize(size.x, size.y);
        }
        renderer.clear();
        if (level) {
            level->update();
            level->draw(window, renderer, assets);
        }
        renderer.present();
        window.swapContext(*context);
    }
}
