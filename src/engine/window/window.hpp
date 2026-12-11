#pragma once
#include <cstdint>
#include <string_view>
#include "config.hpp"
#include "cursor.hpp"
#include "engine/math/int_point.hpp"
#include "engine/window/input/input.hpp"

struct Image;
struct RenderContext;
struct SDL_Window;

class Window {
    struct NativeHandle { void* window = nullptr; void* displayType = nullptr; };
    static constexpr uint64_t NS_PER_SECOND = 1'000'000'000, NS_PER_MS = 1'000'000;
    IntPoint size;
    Cursor cursor;
    Input input;
    SDL_Window* sdlWindow = nullptr;
    uint64_t fps = 60, requiredDelayNs = NS_PER_SECOND / 60, realDelayNs = 0, frameStartNs = 0;
    bool open = true, resized = false, fullscreen = false;
    bool lostFocus = false, gainedFocus = false, focused = true;
    bool relativeMouse = false;
public:
    Window(const std::string_view title, RenderContext& context, const IntPoint size);
    ~Window();
    //
    void close() { open = false; }
    void setRelativeMouse(const bool flag);
    void setFullscreen(const bool flag);
    void setFPS(const uint64_t fps);
    void setIcon(const Image& image);
    //
    bool isOpen()          const noexcept { return open; }
    bool isMouserelative() const noexcept { return relativeMouse; }
    bool isFullscreen()    const noexcept { return fullscreen; }
    bool justResized()     const noexcept { return resized; }
    bool hasLostFocus()    const noexcept { return lostFocus; }
    bool hasGainedFocus()  const noexcept { return gainedFocus; }
    bool isFocused()       const noexcept { return focused; }
    uint64_t getFPS()      const noexcept { return fps; }
    uint64_t getRealFrameDelayNs() const noexcept { return realDelayNs; }
    uint64_t getRealFrameDelayMs() const noexcept { return realDelayNs / NS_PER_MS; }
    uint64_t getTimeNs() const;
    uint64_t getTimeMs() const;
    IntPoint getSize() const noexcept { return size; }
    //
    SDL_Window*  getSDLWindow() const noexcept { return sdlWindow; }
    NativeHandle getNativeHandle() const;
    //
    Cursor& getCursor() noexcept { return cursor; }
    const Input& getInput() const noexcept { return input; }
    //
    void pollEvents();
    void swapFrames(RenderContext& context);
private:
    void makeDelay();
    t1_disable_copy_and_move(Window)
};
