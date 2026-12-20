#pragma once
#include <memory>
#include "engine/math/int_point.hpp"

enum VSyncMode : int { immediate = 0, synchronized = 1, adaptive = -1 };
struct SDL_Window;
class RenderBackend;

// Graphics API selected by the user (settings: display.graphicsApi).
enum class GraphicsApi { opengl, vulkan, direct3d12 };

struct RenderContext {
    RenderContext() = default;
    virtual ~RenderContext() = default;
    virtual bool init(SDL_Window* sdlWindow) = 0;
    virtual void setVSyncMode(VSyncMode mode) = 0;
    virtual void swapBuffers() = 0;
    // Flag must be valid before init!
    virtual int getSDLFlag() const = 0;
    virtual const char* getName() const = 0;
    // Must be called after init(). Backend must not outlive the context.
    virtual std::unique_ptr<RenderBackend> createBackend(const IntPoint size) = 0;
};

// Creates a context for the selected API. Throws std::runtime_error if it is not supported.
std::unique_ptr<RenderContext> createRenderContext(const GraphicsApi api);
