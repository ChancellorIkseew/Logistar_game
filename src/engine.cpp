#include "engine.hpp"
//
#include "engine/io/folders.hpp"
#include "engine/settings/settings.hpp"
#include "level.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "Level" class in hpp.
Engine::Engine(const std::string& windowTitle, const PixelCoord windowSize) :
    window(windowTitle, windowSize) { }
Engine::~Engine() = default;

GUI& Engine::getGUI() { return level->getGUI(); }

void Engine::run() {
    assets.load(window.getRenderer());
    level = std::make_unique<Level>(*this);

    while (window.isOpen()) {
        window.pollEvents();
        window.clear();
        if (level) {
            level->update();
            level->draw(window, assets);
        }
        window.render();
    }
}
