#include "cursor.hpp"
//
#include <SDL3/SDL_mouse.h>
#include "engine/debug/logger.hpp"
#include "engine/io/folders.hpp"

static debug::Logger logger("cursor");

void Cursor::setType(const CursorType type) {
    this->type = type;
    std::filesystem::path path;
    switch (type) {
    case CursorType::arrow:
        path = io::folders::CURSORS / "arrow.png";
        break;
    case CursorType::finger:
        path = io::folders::CURSORS / "finger.png";
        break;

    case CursorType::OS_default:
        SDL_SetCursor(SDL_GetDefaultCursor());
        return;
    // TODO: other types.
    }
    SDL_DestroyCursor(cursor);
    SDL_Surface* surface = SDL_LoadPNG(path.string().c_str());
    if (!surface)
        logger.error("Cold not Load image from file {}", path.string());
    cursor = SDL_CreateColorCursor(surface, 0, 0);
    SDL_SetCursor(cursor);
    SDL_DestroySurface(surface);
}

Cursor::~Cursor() {
    SDL_DestroyCursor(cursor);
}
