#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include "engine/math/float_point.hpp"
#include "engine/render/texture_rect.hpp"

class Atlas;
class Renderer;

namespace text {
    void drawGlyph(Renderer& renderer, char32_t symbol, const FloatPoint position, const uint32_t color) noexcept;
    void drawString(Renderer& renderer, const std::string_view text, const FloatPoint pos, const uint32_t color);
    void setFont(const TextureRect latin, const TextureRect cyrilic, const FloatPoint atlasSize);
}
