#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include "engine/coords/pixel_coord.hpp"
#include "engine/render/texture_rect.hpp"

class Atlas;
class Renderer;

namespace text {
    void drawGlyph(Renderer& renderer, char32_t symbol, const PixelCoord position, const uint32_t color) noexcept;
    void drawString(Renderer& renderer, const std::string_view text, const PixelCoord pos, const uint32_t color);
    void setFont(const TextureRect latin, const TextureRect cyrilic, const PixelCoord atlasSize);
}
