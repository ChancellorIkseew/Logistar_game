#include "engine.hpp"
//
#include "engine/io/folders.hpp"
#include "frontend/frontend.hpp"
#include "level.hpp"
#include "settings/controls.hpp"
#include "settings/settings.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "Level" class in hpp.
Engine::Engine(const std::string_view windowTitle, const IntPoint windowSize) :
    window(windowTitle, windowSize), renderer(window.getSDLWindow(), windowSize) { }
Engine::~Engine() = default;

void Engine::run() {
    assets.load(renderer);
    level = std::make_unique<Level>(*this);

    while (window.isOpen()) {
        window.pollEvents();
        Controls::update(window.getInput());
        if (window.justResized())
            renderer.resize(window.getSize());
        renderer.clear();
        renderer.setTime(float(window.getTimeMs() % 3'600'000) / 1000.f);
        if (level) {
            level->update();
            frontend::update(*this);
            level->draw(window, renderer, assets);
            frontend::drawTopmost(*this);
            if (Settings::gui.showFPS)
                frontend::drawDebugPanel(*this);
        }
        renderer.present(window.getSDLWindow());
        window.makeDelay();
    }
}
