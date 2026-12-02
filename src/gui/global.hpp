#pragma once
#include <cstdint>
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

    inline Input* input;
	inline Renderer* renderer;
	inline Palette palette = DEFAULT_PALETTE;

    IntPoint mousePosition = INVALID_POINT;
    bool mouseClicked = false;

    inline void update(Engine& engine) {
        pw::global::input = &engine.getWindow().getInput();
        pw::global::renderer = &engine.getRenderer();

        FloatPoint pos = input->getMouseCoord();
        mousePosition = IntPoint(pos.x, pos.y);
        mouseClicked = input->jactive(LMB);
    }
}
