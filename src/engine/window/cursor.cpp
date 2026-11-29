#include "cursor.hpp"
//
#include <SDL3/SDL_mouse.h>
#include "engine/render/image.hpp"

Cursor::~Cursor() {
    SDL_DestroyCursor(cursor);
}

void Cursor::setVisible(const bool flag) {
    if (flag) SDL_HideCursor();
    else      SDL_ShowCursor();
}

void Cursor::setImage(const Image& image) {
    SDL_Surface* surface = SDL_CreateSurfaceFrom(image.width, image.height, SDL_PIXELFORMAT_RGBA32,
        (void*)(image.data.data()), image.width * image.channels);
    SDL_DestroyCursor(cursor);
    cursor = SDL_CreateColorCursor(surface, 0, 0);
    SDL_SetCursor(cursor);
    SDL_DestroySurface(surface);
}

void Cursor::setOSDefault() {
    SDL_SetCursor(SDL_GetDefaultCursor());
}
