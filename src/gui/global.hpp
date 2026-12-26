#pragma once
#include <cstdint>
#include <string_view>
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "engine/render/texture_rect.hpp"

class Engine;
class Renderer;
class Texture2D;

namespace pw::global {
    inline Renderer* renderer;
    inline FloatPoint atlasSize;
    inline IntPoint windowSize;
    inline IntPoint mousePos;
    inline float mouseWheelScroll = 0.f;
    inline bool mouseClicked = false;
    inline bool mouseHold = false;

    // update all pw::global state every frame
    void update(Engine& engine);
}

namespace pw::backend {
    void drawRect(IntPoint pos, IntPoint size, uint32_t color);
    void drawTexture(const TextureRect& rect, Texture2D* texture, IntPoint pos, IntPoint size, uint32_t color);
    void drawString(std::string_view str, IntPoint pos, IntPoint glyphSize, uint32_t color);
    bool hovered(IntPoint pos, IntPoint size);
    bool clicked(IntPoint pos, IntPoint size);
}
