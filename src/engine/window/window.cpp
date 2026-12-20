#include "window.hpp"
//
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdexcept>
#include "engine/debug/logger.hpp"
#include "engine/render/image.hpp"
#include "render_context.hpp"

static debug::Logger logger("main_window");

Window::Window(const std::string_view title, RenderContext& context, const IntPoint size) : size(size) {
    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO))
        throw std::runtime_error("Failed to init SDL.");
    sdlWindow = SDL_CreateWindow(title.data(), size.x, size.y, SDL_WINDOW_RESIZABLE | context.getSDLFlag());
    if (!sdlWindow) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("SDL_CreateWindow Error: " + error);
    }
    if (!context.init(sdlWindow)) {
        const std::string error = SDL_GetError();
        SDL_DestroyWindow(sdlWindow);
        SDL_Quit();
        throw std::runtime_error("Render context init error: " + error);
    }
    logger.info("Window created {}x{}, {} context ready.", int(size.x), int(size.y), context.getName());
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
        case SDL_EVENT_WINDOW_RESIZED:
            resized = true;
            SDL_GetWindowSize(sdlWindow, &size.x, &size.y);
            break;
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

uint64_t Window::getTimeNs() const {
    return SDL_GetTicksNS();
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

void Window::swapFrames(RenderContext& context) {
    context.swapBuffers();
    makeDelay();
}

void Window::setIcon(const Image& image) {
    SDL_Surface* surface = SDL_CreateSurfaceFrom(image.width, image.height, SDL_PIXELFORMAT_RGBA32,
        (void*)(image.data.data()), image.width * image.channels);
    SDL_SetWindowIcon(sdlWindow, surface);
    SDL_DestroySurface(surface);
}
