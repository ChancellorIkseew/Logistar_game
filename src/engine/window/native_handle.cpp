#include "window.hpp"
//
#include <SDL3/SDL_video.h>

// Native OS-dependent handle.
Window::NativeHandle Window::getNativeHandle() const {
    NativeHandle handle;
    SDL_PropertiesID id = SDL_GetWindowProperties(sdlWindow);
#if defined(_WIN32)
    handle.window = SDL_GetPointerProperty(id, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    handle.displayType = nullptr; // Windows does not need it.

#elif defined(__APPLE__)
    handle.window = SDL_GetPointerProperty(id, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
    handle.displayType = nullptr; // MacOS does not need it.

#elif defined(__linux__)
    void* display = SDL_GetPointerProperty(id, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
    if (display/*X11*/) {
        handle.displayType = display;
        handle.window = (void*)(uintptr_t)SDL_GetNumberProperty(id, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    }
    else /*Wayland*/ {
        handle.displayType = SDL_GetPointerProperty(id, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
        handle.window = SDL_GetPointerProperty(id, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
    }
#endif
    return handle;
}
