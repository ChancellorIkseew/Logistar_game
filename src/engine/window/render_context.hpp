#pragma once

enum VSyncMode : int { immediate = 0, synchronized = 1, adaptive = -1 };
struct SDL_Window;

struct RenderContext {
    RenderContext() = default;
    virtual ~RenderContext() = default;
    virtual void init(SDL_Window* sdlWindow) = 0;
    virtual void setVSyncMode(VSyncMode mode) = 0;
    virtual void swapBuffers() = 0;
    // Flag must be valid before init!
    virtual int getSDLFlag() const = 0;
};
