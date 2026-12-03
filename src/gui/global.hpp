#pragma once
#include <cstdint>
#include <string_view>
#include "common.hpp"
#include "engine.hpp"
#include "engine/math/int_point.hpp"
#include "engine/window/input/bindnames.hpp"

class Renderer;
class Input;

namespace pw::global {
    struct Palette {
        uint32_t nonInteractive = 0;
        uint32_t idle = 0;
        uint32_t hover = 0;
        uint32_t checked = 0;
        uint32_t text = 0;
    };

    constexpr Palette NULL_PALETTE{};

    constexpr Palette DEFAULT_PALETTE{
        .nonInteractive = 0x5A'6D'75'80,
        .idle = 0x00'09'0D'A0,
        .hover = 0x02'2B'3D'A0,
        .checked = 0xA3'BC'C6'A0,
        .text = 0xFF'FF'FF'FF
    };

    inline IntPoint defautlCheckboxSize = IntPoint(16, 16);

    inline Input* input;
	inline Renderer* renderer;
    inline FloatPoint atlasSize;
	inline Palette palette = DEFAULT_PALETTE;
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
        mouseClicked = input->jactive(LMB);
    }
}

namespace pw::backend {
    void drawRect(IntPoint pos, IntPoint size, uint32_t color);
    void drawTexture(TextureRect rect, Texture2D* texture, IntPoint pos, IntPoint size, uint32_t color);
    void drawString(std::string_view str, IntPoint pos, uint32_t color);
    bool hovered(IntPoint pos, IntPoint size);
    bool clicked(IntPoint pos, IntPoint size);
}
