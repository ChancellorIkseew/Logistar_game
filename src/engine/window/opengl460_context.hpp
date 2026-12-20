#pragma once
#include "render_context.hpp"
#include <SDL3/SDL.h>
#include "engine/render/gl_backend.hpp"

struct OpenGL460Context final : RenderContext {
    bool init(SDL_Window* sdlWindow) final {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        m_glContext = SDL_GL_CreateContext(sdlWindow);
        m_sdlWindow = sdlWindow;
        return m_glContext != nullptr;
    }
    void setVSyncMode(const VSyncMode mode) final {
        SDL_GL_SetSwapInterval(mode);
        int newMode = 0;
        SDL_GL_GetSwapInterval(&newMode);
        m_vSyncMode = VSyncMode(newMode);
    }
    void swapBuffers() final {
        SDL_GL_SwapWindow(m_sdlWindow);
    }
    int getSDLFlag() const final {
        return SDL_WINDOW_OPENGL;
    }
    const char* getName() const final {
        return "OpenGL 4.6 Core";
    }
    std::unique_ptr<RenderBackend> createBackend(const IntPoint size) final {
        return std::make_unique<GLBackend>(size);
    }
    ~OpenGL460Context() final {
        if (m_glContext) SDL_GL_DestroyContext(m_glContext);
    }
private:
    SDL_GLContext m_glContext = nullptr;
    SDL_Window* m_sdlWindow = nullptr;
    VSyncMode m_vSyncMode = VSyncMode::synchronized;
};
