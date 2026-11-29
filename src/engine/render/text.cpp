#include "text.hpp"
//
#include "atlas.hpp"
#include "config.hpp"
#include "engine/math/math.hpp"
#include "renderer.hpp"
#include "texture_rect.hpp"

constexpr char32_t CYRILIC_BEGIN = 1024U;
constexpr char32_t SYMBOLS_PER_LINE = 16U;
constexpr float GLYPH_SIZE = 16.0f;
static FloatPoint startLatin;
static FloatPoint startCyrilic;
static FloatPoint atlasSize;

void text::drawGlyph(Renderer& renderer, char32_t symbol, const FloatPoint position, const uint32_t color) noexcept {
    TextureRect glyphRect = TextureRect(startLatin.x, startLatin.y, GLYPH_SIZE / atlasSize.x, GLYPH_SIZE / atlasSize.y);
    if (symbol >= CYRILIC_BEGIN) {
        glyphRect.x = startCyrilic.x;
        glyphRect.y = startCyrilic.y;
        symbol -= CYRILIC_BEGIN;
    }
    glyphRect.x += static_cast<float>(symbol % SYMBOLS_PER_LINE) * GLYPH_SIZE / atlasSize.x;
    glyphRect.y += static_cast<float>(symbol / SYMBOLS_PER_LINE) * GLYPH_SIZE / atlasSize.y;

    renderer.draw(glyphRect, position, FloatPoint(GLYPH_SIZE, GLYPH_SIZE), FloatPoint(0.f, 0.f), 0.f, color);
}

void text::drawString(Renderer& renderer, const std::string_view text, const FloatPoint position, const uint32_t color) {
    FloatPoint glyphPosition = FloatPoint(t1::ceil(position));
    for (const char it : text) {
        if (it != ' ')
            text::drawGlyph(renderer, it, glyphPosition, color);
        glyphPosition.x += GLYPH_SIZE / 2.0f;
    }
}

void text::setFont(const TextureRect latin, const TextureRect cyrilic, const FloatPoint atlasSize) {
    startLatin.x = latin.x;
    startLatin.y = latin.y;
    startCyrilic.x = cyrilic.x;
    startCyrilic.y = cyrilic.y;
    ::atlasSize = atlasSize;
}
