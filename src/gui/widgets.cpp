#include "common.hpp"
#include "global.hpp"
#include "engine/math/math.hpp"
#include "utfcpp/utf8.h"

namespace pwb = pw::backend;
static constexpr uint32_t WHITE = 0xFF'FF'FF'FF;

static constexpr IntPoint countSize(IntPoint sizeProp, IntPoint alt) {
    return (sizeProp == pw::INVALID_POINT) ? alt : sizeProp;
}

pw::Canvas::Canvas(CanvasProps props) :
    m_size(props.size), m_margin(props.margin), m_layout(props.layout) {
    m_cursor = IntPoint(props.padding, props.padding) + props.pos;
    pwb::drawRect(props.pos, m_size, props.color);
}

//returns widget position
IntPoint pw::Canvas::moveCursor(IntPoint posProp, IntPoint widgetSize) noexcept {
    if (posProp == pw::INVALID_POINT) {
        posProp = m_cursor;
        if (m_layout == pw::Layout::vertical)
            m_cursor.y += widgetSize.y + m_margin;
        else
            m_cursor.x += widgetSize.x + m_margin;
    }
    return posProp;
}

void pw::icon(Canvas& c, TextureRect rect, Texture2D* texture, IconProps props) {
    const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
    const IntPoint pos = c.moveCursor(props.pos, size);
    pwb::drawTexture(rect, texture, pos, size, WHITE);
}

bool pw::iconButton(Canvas& c, TextureRect rect, Texture2D* texture, IconButtonProps props) {
    const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
    const IntPoint pos = c.moveCursor(props.pos, size);
    const uint32_t color = pwb::hovered(pos, size) ? props.colorHover : props.colorIdle;
    pwb::drawTexture(rect, texture, pos, size, WHITE);
    pwb::drawRect(pos, size, color);
    return pwb::clicked(pos, size);
}

void pw::label(Canvas& c, std::string_view str, LabelProps props) {
    const int distance = utf8::distance(str.cbegin(), str.cend());
    const IntPoint size = countSize(props.size, IntPoint(distance * props.glyphSize.x, props.glyphSize.y));
    const IntPoint pos = c.moveCursor(props.pos, size);
    pwb::drawString(str, pos, props.glyphSize, props.color);
}

bool pw::button(Canvas& c, std::string_view str, ButtonProps props) {
    const int distance = utf8::distance(str.cbegin(), str.cend());
    const IntPoint textSize(distance * props.glyphSize.x, props.glyphSize.y);
    const IntPoint MIN_MARGIN(4, 4);

    const IntPoint size = countSize(props.size, textSize + MIN_MARGIN);
    const IntPoint margin = (size - textSize) / 2;
    const IntPoint pos = c.moveCursor(props.pos, size);

    pwb::drawRect(pos, size, pwb::hovered(pos, size) ? props.colorHover : props.colorIdle);
    pwb::drawString(str, pos + margin, props.glyphSize, props.colorText);
    return pwb::clicked(pos, size);
}

bool pw::checkbox(Canvas& c, bool& flag, CheckboxProps props) {
    const IntPoint pos = c.moveCursor(props.pos, props.size);

    uint32_t color = props.colorIdle;
    if (pwb::hovered(pos, props.size))
        color = props.colorHover;
    if (flag)
        color = props.colorChecked;

    pwb::drawRect(pos, props.size, color);
    if (pwb::clicked(pos, props.size)) flag = !flag;
    return flag;
}

bool pw::iconCheckbox(Canvas& c, bool& flag, TextureRect rect, Texture2D* texture, IconCheckboxProps props) {
    const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
    const IntPoint pos = c.moveCursor(props.pos, size);

    //mb change color logic later
    uint32_t color = props.colorIdle;
    if (pwb::hovered(pos, size))
        color = props.colorHover;
    if (flag)
        color = props.colorChecked;

    pwb::drawTexture(rect, texture, pos, size, WHITE);
    pwb::drawRect(pos, size, color);
    if (pwb::clicked(pos, size)) flag = !flag;
    return flag;
}
