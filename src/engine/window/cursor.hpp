#pragma once
#include "config.hpp"

struct Image;
struct SDL_Cursor;

class Cursor {
    SDL_Cursor* cursor = nullptr;
public:
    Cursor() = default;
    ~Cursor();
    //
    void setVisible(const bool flag);
    void setImage(const Image& image);
    void setOSDefault();
private:
    t1_disable_copy_and_move(Cursor)
};
