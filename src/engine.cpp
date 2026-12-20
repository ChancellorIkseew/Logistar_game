#include "engine.hpp"
//
#include "engine/io/folders.hpp"
#include "settings/settings.hpp"
#include "engine/window/opengl460_context.hpp"
#include "level.hpp"
#include "frontend/frontend.hpp"

// Constuctor and destructor in cpp are needed for forward declaraton "Level" class in hpp.
Engine::Engine(const std::string_view windowTitle, const IntPoint windowSize) :
    context(std::make_unique<OpenGL460Context>()), window(windowTitle, *context, windowSize),
    renderer(context->createBackend(windowSize), windowSize) {}
Engine::~Engine() = default;

void Engine::run() {
    assets.load(renderer);
    level = std::make_unique<Level>(*this);

    while (window.isOpen()) {
        window.pollEvents();
        if (window.justResized())
            renderer.resize(window.getSize());
        renderer.clear();
        if (level) {
            level->update();
            frontend::update(*this);
            level->draw(window, renderer, assets);
            frontend::drawTopmost(*this);
            if (Settings::gui.showFPS)
                frontend::drawDebugPanel(*this);
        }
        renderer.present();
        window.swapFrames(*context);
    }
}
