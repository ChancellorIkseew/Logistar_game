#pragma once
#include <cstdint>
#include <string_view>
#include "common.hpp"
#include "engine.hpp"
#include "engine/math/int_point.hpp"
#include "settings/bindnames.hpp"

class Renderer;
class Input;

namespace pw::global {
    inline IntPoint defautlCheckboxSize = IntPoint(16, 16);

    inline const Input* input;
    inline Renderer* renderer;
    inline FloatPoint atlasSize;
    inline IntPoint windowSize = INVALID_POINT;

    inline IntPoint mousePosition = INVALID_POINT;
    inline bool mouseClicked = false;

    inline void update(Engine& engine) {
        pw::global::input = &engine.getWindow().getInput();
        pw::global::renderer = &engine.getRenderer();
        atlasSize = engine.getAssets().getAtlas().getSize();
        windowSize = engine.getWindow().getSize();

        FloatPoint pos = input->getMouseCoord();
        mousePosition = IntPoint(pos.x, pos.y);
        mouseClicked = input->jactive(Key::mouse_btn_left);
    }
}

namespace pw::backend {
    void drawRect(IntPoint pos, IntPoint size, uint32_t color);
    void drawTexture(TextureRect rect, Texture2D* texture, IntPoint pos, IntPoint size, uint32_t color);
    void drawString(std::string_view str, IntPoint pos, IntPoint glyphSize, uint32_t color);
    bool hovered(IntPoint pos, IntPoint size);
    bool clicked(IntPoint pos, IntPoint size);
}
