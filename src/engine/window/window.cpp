#include "window.hpp"
//
#include <SDL3/SDL.h>
#include <stdexcept>
#include <thread>
#include "engine/debug/logger.hpp"
#include "engine/io/folders.hpp"
#include "engine/io/io.hpp"
#include "engine/render/load_png.hpp"

static std::filesystem::path ICON_PATH = io::folders::RES / "icon.png";
static debug::Logger logger("main_window");

static inline void loadIcon(SDL_Window* window) {
    Image image = loadPNG(io::readFile(ICON_PATH));
    SDL_Surface* surface = SDL_CreateSurfaceFrom(image.width, image.height, SDL_PIXELFORMAT_RGBA32, image.data.data(), 4);
    SDL_SetWindowIcon(window, surface);
}

SDLContext::SDLContext(const std::string& title, const PixelCoord size) {
    if (!SDL_Init(SDL_INIT_VIDEO))
        throw std::runtime_error("Could not init SDL");
    sdlWindow = SDL_CreateWindow(title.c_str(), int(size.x), int(size.y), SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
    if (!sdlWindow) {
        const std::string error = SDL_GetError();
        SDL_Quit();
        throw std::runtime_error("SDL_CreateWindow Error: " + error);
    }
}

SDLContext::~SDLContext() {
    SDL_DestroyWindow(sdlWindow);
    SDL_Quit();
}

MainWindow::MainWindow(const std::string& title, const PixelCoord size) :
    SDLContext(title, size), size(size), renderer(sdlWindow, size) {
    loadIcon(sdlWindow);
}

void MainWindow::setFPS(const uint64_t fps) {
    this->fps = fps;
    requiredDelayNs = NS_PER_SECOND / fps;
}

void MainWindow::setFullscreen(const bool flag) {
    fullscreen = flag;
    SDL_SetWindowFullscreen(sdlWindow, flag);
}

void MainWindow::pollEvents() {
    input.reset(sdlWindow);
    SDL_Event event;
    resized = lostFocus = gainedFocus = false;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            close();
            break;
        case SDL_EVENT_WINDOW_RESIZED:{
            resized = true;
            int x = 0, y = 0;
            SDL_GetWindowSize(sdlWindow, &x, &y);
            size = PixelCoord(x, y);
            renderer.resize(x, y);
            break;}
        case SDL_EVENT_WINDOW_FOCUS_LOST:
            lostFocus = true;
            focused = false;
            break;
        case SDL_EVENT_WINDOW_FOCUS_GAINED:
            gainedFocus = true;
            focused = true;
            break;
        default:
            input.update(event);
            break;
        }
    }
    lostFocus = lostFocus && !focused;
    gainedFocus = gainedFocus && focused;
}

uint64_t MainWindow::getTimeMs() const {
    return SDL_GetTicks();
}

void MainWindow::makeDelay() {
    const uint64_t frameTimeNs = SDL_GetTicksNS() - frameStartNs;
    if (frameTimeNs < requiredDelayNs)
        SDL_DelayNS(requiredDelayNs - frameTimeNs);
    realDelayNs = std::max(frameTimeNs, requiredDelayNs);
    frameStartNs += realDelayNs;
}

void MainWindow::takeScreenshot(const std::filesystem::path& path) const {
    if (!io::folders::createOrCheckFolder(path.parent_path())) {
        logger.error("Failed to create or find directory.");
        return;
    }
    Image screenshoot = renderer.takeScreenshot();
    if (screenshoot.data.empty()) {
        logger.error("Failed to take screenshot.");
        return;
    }/*
    std::thread thread([path, windowSurface = std::move(windowSurface)]() mutable {
        if (SDL_SavePNG(windowSurface.raw(), path.string().c_str()))
            logger.info("Screenshot saved. Path: {}", path.string());
        else
            logger.error("SDL_SavePNG error: {}", SDL_GetError());
        });
    thread.detach();*/
}
