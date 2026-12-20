#include "global.hpp"
//
#include <utfcpp/utf8.h>
#include "engine/math/math.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/text.hpp"

static constexpr FloatPoint ORIGIN = FloatPoint(0, 0);
namespace pwb = pw::backend;
namespace pwg = pw::global;

bool pwb::hovered(IntPoint pos, IntPoint size) {
    return mh::contains(pos, pos + size, pwg::mousePosition);
}
bool pwb::clicked(IntPoint pos, IntPoint size) {
    return pwg::mouseClicked && hovered(pos, size);
}

void pwb::drawRect(IntPoint pos, IntPoint size, uint32_t color) {
    pwg::renderer->drawRect(FloatPoint(pos.x, pos.y), FloatPoint(size.x, size.y), ORIGIN, 0.f, color);
}
void pwb::drawTexture(TextureRect rect, TextureHandle texture, IntPoint pos, IntPoint size, uint32_t color) {
    FloatPoint floatPos(pos.x, pos.y);
    FloatPoint floatSize(size.x, size.y);
    if (texture.v != 0)  pwg::renderer->draw(rect, floatPos, floatSize, ORIGIN, 0.f, color);
    else pwg::renderer->draw(texture, rect, floatPos, floatSize, ORIGIN, 0.f, color);
}
void pwb::drawString(std::string_view str, IntPoint pos, IntPoint glyphSize, uint32_t color) {
    FloatPoint glyphPosition(pos.x, pos.y);
    auto current = str.begin();
    const auto end = str.cend();

    while (current != end) {
        const char32_t symbol = utf8::next(current, end);
        //
        if (symbol == '\n') {
            glyphPosition.x = pos.x;
            glyphPosition.y += glyphSize.y * 1.5;
            continue;
        }
        if (symbol != ' ')
            text::drawGlyph(*pwg::renderer, symbol, glyphPosition, color); //implement glyphSize later
        glyphPosition.x += glyphSize.x;
    }
}
