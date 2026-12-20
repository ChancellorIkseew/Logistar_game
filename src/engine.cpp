#include "engine.hpp"
//
#include "engine/io/folders.hpp"
#include "engine/settings/settings.hpp"
#include "engine/window/opengl460_context.hpp"
#include "engine/window/sdlgpu_context.hpp"
#include "level.hpp"
#include "frontend/frontend.hpp"

static std::unique_ptr<RenderContext> createRenderContext(const std::string& name) {
    if (name == "vulkan")     return std::make_unique<SDLGPUContext>("vulkan");
    if (name == "direct3d12") return std::make_unique<SDLGPUContext>("direct3d12");
    return std::make_unique<OpenGL460Context>();
}

// Constuctor and destructor in cpp are needed for forward declaraton "Level" class in hpp.
Engine::Engine(const std::string_view windowTitle, const IntPoint windowSize) :
    context(createRenderContext(Settings::display.graphicsApi)),
    window(windowTitle, *context, windowSize), renderer(*context, windowSize) { }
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
