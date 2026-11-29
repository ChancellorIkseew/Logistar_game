#pragma once
#include "config.hpp"

struct Image;

class Texture2D {
    unsigned int textureID = 0;
public:
    Texture2D(const Image& image);
    ~Texture2D();
    //
    unsigned int getID() const { return textureID; }
private:
    t1_disable_copy_and_move(Texture2D)
};
