#include "window.hpp"
//
#include <SDL3/SDL.h>
#include "engine/debug/logger.hpp"
#include "engine/render/image.hpp"
#include "render_context.hpp"

static debug::Logger logger("main_window");

Window::Window(const std::string_view title, RenderContext& context, const PixelCoord size) : size(size) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        logger.error("Could not init SDL.");
        return;
    }
    sdlWindow = SDL_CreateWindow(title.data(), int(size.x), int(size.y), SDL_WINDOW_RESIZABLE | context.getSDLFlag());
    if (!sdlWindow) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        logger.error("SDL_CreateWindow Error: " + error);
        return;
    }
    context.init(sdlWindow);
    logger.info("Window created {}x{}, OpenGL 4.6 Core context ready.", int(size.x), int(size.y));
}

Window::~Window() {
    if (sdlWindow)
        SDL_DestroyWindow(sdlWindow);
    SDL_Quit();
}

void Window::setFPS(const uint64_t newFps) {
    fps = newFps;
    requiredDelayNs = NS_PER_SECOND / fps;
}

void Window::setFullscreen(const bool flag) {
    fullscreen = flag;
    SDL_SetWindowFullscreen(sdlWindow, flag);
}

void Window::setRelativeMouse(const bool flag) {
    relativeMouse = flag;
    SDL_SetWindowRelativeMouseMode(sdlWindow, flag);
}

void Window::pollEvents() {
    input.reset(sdlWindow);
    SDL_Event event;
    resized = lostFocus = gainedFocus = false;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            close();
            break;
        case SDL_EVENT_WINDOW_RESIZED: {
            resized = true;
            int x = 0, y = 0;
            SDL_GetWindowSize(sdlWindow, &x, &y);
            size = PixelCoord(x, y);
            break;
        }
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            lostFocus = true; focused = false; break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            gainedFocus = true; focused = true; break;
        default:
            input.update(event);
            break;
        }
    }
    lostFocus = lostFocus && !focused;
    gainedFocus = gainedFocus && focused;
}

uint64_t Window::getTimeMs() const {
    return SDL_GetTicks();
}

void Window::makeDelay() {
    const uint64_t frameTimeNs = SDL_GetTicksNS() - frameStartNs;
    if (frameTimeNs < requiredDelayNs)
        SDL_DelayNS(requiredDelayNs - frameTimeNs);
    realDelayNs = std::max(frameTimeNs, requiredDelayNs);
    frameStartNs += realDelayNs;
}

void Window::swapContext(RenderContext& context) {
    context.swapBuffers();
    makeDelay();
}

void Window::setIcon(const Image& image) {
    SDL_Surface* surface = SDL_CreateSurfaceFrom(image.width, image.height, SDL_PIXELFORMAT_RGBA32,
        (void*)(image.data.data()), image.width * image.channels);
    SDL_SetWindowIcon(sdlWindow, surface);
    SDL_DestroySurface(surface);
}
