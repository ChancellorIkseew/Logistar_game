#include "common.hpp"
#include "global.hpp"
#include "engine/math/math.hpp"
#include <utfcpp/utf8.h>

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

IntPoint pw::Row::moveCursor(IntPoint posProp, IntPoint widgetSize) noexcept {
    IntPoint pos(m_x, m_rowPos.y);
    m_x += widgetSize.x + m_canvas.getMargin();
    if (widgetSize.y > m_maxH) m_maxH = widgetSize.y;
    return pos;
}

void pw::icon(ICanvas& c, TextureRect rect, Texture2D* texture, IconProps props) {
    const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
    const IntPoint pos = c.moveCursor(props.pos, size);
    pwb::drawTexture(rect, texture, pos, size, WHITE);
}

bool pw::iconButton(ICanvas& c, TextureRect rect, Texture2D* texture, IconButtonProps props, bool checked) {
    const IntPoint size = countSize(props.size, IntPoint(int(rect.w * global::atlasSize.x), int(rect.h * global::atlasSize.y)));
    const IntPoint pos = c.moveCursor(props.pos, size);
    const uint32_t color = checked ? props.colorChecked : pwb::hovered(pos, size) ? props.colorHover : props.colorIdle;
    pwb::drawTexture(rect, texture, pos, size, WHITE);
    pwb::drawRect(pos, size, color);
    return pwb::clicked(pos, size);
}

void pw::label(ICanvas& c, std::string_view str, LabelProps props) {
    const int distance = utf8::distance(str.cbegin(), str.cend());
    const IntPoint size = countSize(props.size, IntPoint(distance * props.glyphSize.x, props.glyphSize.y));
    const IntPoint pos = c.moveCursor(props.pos, size);
    pwb::drawString(str, pos, props.glyphSize, props.color);
}

bool pw::button(ICanvas& c, std::string_view str, ButtonProps props, bool checked) {
    const int distance = utf8::distance(str.cbegin(), str.cend());
    const IntPoint textSize(distance * props.glyphSize.x, props.glyphSize.y);
    const IntPoint MIN_MARGIN(4, 4);

    const IntPoint size = countSize(props.size, textSize + MIN_MARGIN);
    const IntPoint margin = (size - textSize) / 2;
    const IntPoint pos = c.moveCursor(props.pos, size);
    const uint32_t color = checked ? props.colorChecked : pwb::hovered(pos, size) ? props.colorHover : props.colorIdle;

    pwb::drawRect(pos, size, color);
    pwb::drawString(str, pos + margin, props.glyphSize, props.colorText);
    return pwb::clicked(pos, size);
}

bool pw::checkbox(ICanvas& c, bool& flag, CheckboxProps props) {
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

bool pw::namedCheckbox(ICanvas& c, bool& flag, std::string_view str, NamedCheckboxProps props) {
    const IntPoint pos = c.moveCursor(props.pos, props.size);
    const IntPoint textPos(pos.x + props.size.x + c.getMargin(), pos.y);

    uint32_t color = props.colorIdle;
    if (pwb::hovered(pos, props.size))
        color = props.colorHover;
    if (flag)
        color = props.colorChecked;

    pwb::drawRect(pos, props.size, color);
    pwb::drawString(str, textPos, props.glyphSize, props.colorText);
    if (pwb::clicked(pos, props.size)) flag = !flag;
    return flag;
}

bool pw::iconCheckbox(ICanvas& c, bool& flag, TextureRect rect, Texture2D* texture, IconCheckboxProps props) {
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

struct SliderDrag {
    bool     active = false;
    IntPoint pos;
    IntPoint size;
};
static SliderDrag s_drag;

bool pw::slider(ICanvas& c, float& value, SliderProps props) {
    const IntPoint size = props.size;
    const IntPoint pos = c.moveCursor(props.pos, size);

    const float range = props.max - props.min;
    value = mh::clamp(value, props.min, props.max);

    const IntPoint handleSize(size.y, size.y);
    const int travel = size.x - handleSize.x;
    const float t = (value - props.min) / range; // default 0..1
    const IntPoint handlePos(pos.x + int(t * travel), pos.y);

    // Сброс при отпускании LMB
    if (s_drag.active && !pw::global::input->active(Key::mouse_btn_left))
        s_drag = {};

    const auto mouseToValue = [&]() -> float {
        const int relX = pw::global::mousePosition.x - pos.x - handleSize.x / 2;  // центрируем handle на курсоре
        float nt = float(relX) / float(travel);
        if (nt < 0.f) nt = 0.f;
        if (nt > 1.f) nt = 1.f;
        return props.min + nt * range;
        };

    bool changed = false;
    const bool hoveredAny = pwb::hovered(pos, size);

    // Начало drag — клик в любом месте слайдера (track или handle).
    // Продолжение drag — пока этот слайдер активен и LMB удерживается.
    if (!s_drag.active && pwb::clicked(pos, size)) {
        s_drag = { true, pos, size };
        const float v = mouseToValue();
        if (v != value) { value = v; changed = true; }
    }
    // Продолжение drag: этот слайдер — тот, что начал drag (rect совпадает)
    else if (s_drag.active && s_drag.pos == pos && s_drag.size == size) {
        const float v = mouseToValue();
        if (v != value) { value = v; changed = true; }
    }

    // Опционально: колесо мыши, когда курсор над слайдером и мы не тащим.
    if (props.wheelStep > 0.f && hoveredAny && !s_drag.active) {
        const MouseWheelScroll wheel = pw::global::input->getMouseWheelScroll();
        if (wheel != MouseWheelScroll::none) {
            const float dir = (wheel == MouseWheelScroll::up) ? 1.f : -1.f;
            float v = value + dir * props.wheelStep;
            if (v < props.min) v = props.min;
            if (v > props.max) v = props.max;
            if (v != value) { value = v; changed = true; }
        }
    }

    const int fillW = int(t * travel);
    pwb::drawRect(pos, size, props.colorTrack);
    pwb::drawRect(pos, IntPoint(fillW, size.y), props.colorTrackFill);
    pwb::drawRect(handlePos, handleSize, props.colorHandle);
    return changed;
}
