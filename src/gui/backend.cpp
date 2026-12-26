#include "global.hpp"
//
#include <utfcpp/utf8.h>
#include "engine.hpp"
#include "engine/math/math.hpp"
#include "engine/render/text.hpp"

static constexpr FloatPoint ORIGIN = FloatPoint(0, 0);
namespace pwb = pw::backend;
namespace pwg = pw::global;

void pwg::update(Engine& engine) {
    pw::global::renderer = &engine.getRenderer();
    atlasSize = engine.getAssets().getAtlas().getSize();
    windowSize = engine.getWindow().getSize();

    const Input& input = engine.getWindow().getInput();
    mouseWheelScroll = input.getMouseWheelScroll().y;
    mousePos = mh::toInt(input.getMousePos());
    mouseClicked = input.jactive(Key::mouse_btn_left);
    mouseHold = input.active(Key::mouse_btn_left);
}

bool pwb::hovered(IntPoint pos, IntPoint size) {
    return mh::contains(pos, pos + size, pwg::mousePos);
}
bool pwb::clicked(IntPoint pos, IntPoint size) {
    return pwg::mouseClicked && hovered(pos, size);
}

void pwb::drawRect(IntPoint pos, IntPoint size, uint32_t color) {
    pwg::renderer->drawRect(FloatPoint(pos.x, pos.y), FloatPoint(size.x, size.y), ORIGIN, 0.f, color);
}
void pwb::drawTexture(const TextureRect& rect, Texture2D* texture, IntPoint pos, IntPoint size, uint32_t color) {
    FloatPoint floatPos(pos.x, pos.y);
    FloatPoint floatSize(size.x, size.y);
    if (!texture)  pwg::renderer->draw(rect, floatPos, floatSize, ORIGIN, 0.f, color);
    else pwg::renderer->draw(*texture, rect, floatPos, floatSize, ORIGIN, 0.f, color);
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
