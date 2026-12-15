#pragma once
#include "config.hpp"
#include "engine/math/int_point.hpp"

class LightmapFramebuffer {
    unsigned int fbo = 0;
    unsigned int textureID = 0;
    IntPoint currentSize;

public:
    LightmapFramebuffer(const IntPoint size);
    ~LightmapFramebuffer();
    void init(const IntPoint size);
    void resize(const IntPoint size);
    void bindForRender() const noexcept;
    unsigned int getTextureID() const noexcept;
private:
    void cleanup();
    t1_disable_copy_and_move(LightmapFramebuffer)
};
