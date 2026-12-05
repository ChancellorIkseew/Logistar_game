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

bool pw::namedCheckbox(Canvas& c, bool& flag, std::string_view str, NamedCheckboxProps props) {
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

bool pw::slider(Canvas& c, float& value, SliderProps props) {
    const IntPoint size = countSize(props.size, IntPoint(120, 20));
    const IntPoint pos = c.moveCursor(props.pos, size);

    const float span = props.max - props.min;
    const float range = (span > 0.f) ? span : 1.f;   // защита от min >= max

    if (value < props.min) value = props.min;
    if (value > props.max) value = props.max;

    // Геометрия: квадратный handle размером с высоту слайдера,
    // ходит по X на величину (size.x - handleW).
    const int   handleW = size.y;
    const int   handleH = size.y;
    const int   travel = (size.x > handleW) ? (size.x - handleW) : 1;
    const float t = (value - props.min) / range;          // 0..1
    const IntPoint handlePos(pos.x + int(t * travel), pos.y);
    const IntPoint handleSize(handleW, handleH);
    const int   trackY = pos.y + (size.y - props.trackHeight) / 2;
    const IntPoint trackPos(pos.x, trackY);
    const IntPoint trackSize(size.x, props.trackHeight);

    // Состояние drag — один слот на все слайдеры, ключём служит адрес value,
    // чтобы несколько слайдеров на одном экране не конфликтовали.
    static const float* s_dragging = nullptr;
    // Сброс зависшего состояния: если LMB не удерживается, никто не тащит.
    // (хватит одного вызова slider() в кадре, чтобы очистить.)
    if (s_dragging != nullptr && !pw::global::input->active(LMB))
        s_dragging = nullptr;

    const bool hoveredAny = pwb::hovered(pos, size);
    const bool hoveredHandle = pwb::hovered(handlePos, handleSize);

    const auto mouseToValue = [&]() -> float {
        const int relX = pw::global::mousePosition.x - pos.x - handleW / 2;  // центрируем handle на курсоре
        float nt = float(relX) / float(travel);
        if (nt < 0.f) nt = 0.f;
        if (nt > 1.f) nt = 1.f;
        return props.min + nt * range;
        };

    bool changed = false;

    // Начало drag — клик в любом месте слайдера (track или handle).
    // Продолжение drag — пока этот слайдер активен и LMB удерживается.
    if (s_dragging == nullptr && pwb::clicked(pos, size)) {
        s_dragging = &value;
        const float v = mouseToValue();
        if (v != value) { value = v; changed = true; }
    }
    else if (s_dragging == &value) {
        const float v = mouseToValue();
        if (v != value) { value = v; changed = true; }
    }

    // Опционально: колесо мыши, когда курсор над слайдером и мы не тащим.
    if (props.wheelStep > 0.f && hoveredAny && s_dragging == nullptr) {
        const MouseWheelScroll wheel = pw::global::input->getMouseWheelScroll();
        if (wheel != MouseWheelScroll::none) {
            const float dir = (wheel == MouseWheelScroll::up) ? 1.f : -1.f;
            float v = value + dir * props.wheelStep;
            if (v < props.min) v = props.min;
            if (v > props.max) v = props.max;
            if (v != value) { value = v; changed = true; }
        }
    }

    pwb::drawRect(trackPos, trackSize, props.colorTrack);
    const int fillW = int(t * travel) + handleW / 2;
    pwb::drawRect(trackPos, IntPoint(fillW, props.trackHeight), props.colorFill);
    const bool isActive = hoveredHandle || (s_dragging == &value);
    pwb::drawRect(handlePos, handleSize, isActive ? props.colorHandleHover : props.colorHandle);
    return changed;
}
