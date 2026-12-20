#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include "config.hpp"
#include "engine/math/int_point.hpp"
#include "engine/render/texture_rect.hpp"
#include "engine/render/texture_2d.hpp"

namespace pw {
    inline constexpr uint32_t INVALID_COLOR = 0xFF'FF'FF'00;
    inline constexpr IntPoint INVALID_POINT = IntPoint(INT_MIN, INT_MIN);

    namespace cl{
        inline constexpr uint32_t NON_INTERACTIVE = 0x5A'6D'75'80;
        inline constexpr uint32_t IDLE            = 0x00'09'0D'A0;
        inline constexpr uint32_t HOVER           = 0x02'2B'3D'A0;
        inline constexpr uint32_t CHECKED         = 0xA3'BC'C6'A0;
        inline constexpr uint32_t TEXT            = 0xFF'FF'FF'FF;
    }

    enum class Layout : uint8_t { vertical, hotizontal };

    struct CanvasProps {
        IntPoint size = INVALID_POINT;
        IntPoint pos = INVALID_POINT;
        Layout layout = Layout::vertical;
        uint32_t color = cl::NON_INTERACTIVE;
        int padding = 8;
        int margin = 5;
        constexpr IntPoint sizeFromSameWidgets(IntPoint widgetSize, int count) const noexcept {
            int x, y;
            if (layout == Layout::vertical) {
                x = widgetSize.x + padding * 2;
                y = widgetSize.y * count + margin * (count - 1) + padding * 2;
            }
            else {
                y = widgetSize.y + padding * 2;
                x = widgetSize.x * count + margin * (count - 1) + padding * 2;
            }
            return IntPoint(x, y);
        }

        constexpr int fillW() const noexcept { return size.x - padding * 2; }
        constexpr int fillH() const noexcept { return size.y - padding * 2; }
    };

    struct LabelProps {
        IntPoint glyphSize = IntPoint(8, 16); //default
        IntPoint size = INVALID_POINT;
        IntPoint pos = INVALID_POINT;
        uint32_t color = cl::TEXT;
    };

    struct ButtonProps {
        IntPoint glyphSize = IntPoint(8, 16); //default
        IntPoint size = INVALID_POINT;
        IntPoint pos = INVALID_POINT;
        uint32_t colorIdle = cl::IDLE;
        uint32_t colorHover = cl::HOVER;
        uint32_t colorChecked = cl::CHECKED;
        uint32_t colorText = cl::TEXT;
    };

    struct IconProps {
        IntPoint size = INVALID_POINT;
        IntPoint pos = INVALID_POINT;
    };

    struct IconButtonProps {
        IntPoint size = INVALID_POINT;
        IntPoint pos = INVALID_POINT;
        uint32_t colorIdle = cl::IDLE;
        uint32_t colorHover = cl::HOVER;
        uint32_t colorChecked = cl::CHECKED;
    };

    struct CheckboxProps {
        IntPoint size = IntPoint(16, 16);
        IntPoint pos = INVALID_POINT;
        uint32_t colorIdle = cl::IDLE;
        uint32_t colorHover = cl::HOVER;
        uint32_t colorChecked = cl::CHECKED;
    };

    struct NamedCheckboxProps {
        IntPoint glyphSize = IntPoint(8, 16); //default
        IntPoint size = IntPoint(16, 16);
        IntPoint pos = INVALID_POINT;
        uint32_t colorIdle = cl::IDLE;
        uint32_t colorHover = cl::HOVER;
        uint32_t colorChecked = cl::CHECKED;
        uint32_t colorText = cl::TEXT;
    };

    struct IconCheckboxProps {
        IntPoint size = INVALID_POINT;
        IntPoint pos = INVALID_POINT;
        uint32_t colorIdle = cl::IDLE;
        uint32_t colorHover = cl::HOVER;
        uint32_t colorChecked = cl::CHECKED;
    };

    struct SliderProps {
        IntPoint size = IntPoint(200, 16);
        IntPoint pos = INVALID_POINT;
        float  min = 0.f;
        float  max = 1.f;
        float  wheelStep = 0.f;
        uint32_t colorTrack = cl::IDLE;
        uint32_t colorTrackFill = cl::CHECKED;
        uint32_t colorHandle = cl::CHECKED | 0x00'00'00'FF;
    };

    struct ICanvas {
        virtual IntPoint moveCursor(IntPoint posProp, IntPoint widgetSize) noexcept = 0;
        virtual int getMargin() const noexcept = 0;
        // no virtual destructor
    };

    class Canvas : public ICanvas {
        IntPoint m_size, m_cursor;
        int m_margin;
        Layout m_layout;
    public:
        Canvas(CanvasProps props);
        //
        IntPoint moveCursor(IntPoint posProp, IntPoint widgetSize) noexcept final;
        void setCursor(IntPoint cursor) noexcept { m_cursor = cursor; };
        //
        IntPoint getCursor() const noexcept { return m_cursor; }
        IntPoint getSize()   const noexcept { return m_size; }
        int      getMargin() const noexcept final { return m_margin; }
    };

    class Row : public ICanvas {
        Canvas& m_canvas;
        IntPoint m_rowPos;
        int m_x, m_maxH = 0;
        bool m_valid = true;
    public:
        explicit Row(Canvas& parent) : m_canvas(parent) {
            m_rowPos = parent.getCursor();
            m_x = m_rowPos.x;
        }
        ~Row() {
            if (m_valid) end();
        }
        IntPoint moveCursor(IntPoint posProp, IntPoint widgetSize) noexcept final;
        int      getMargin() const noexcept final { return m_canvas.getMargin(); }
        void end() {
            m_valid = false;
            m_canvas.setCursor(m_rowPos + IntPoint(0, m_maxH + m_canvas.getMargin()));
        }
        Canvas& canvas() noexcept { return m_canvas; }
    private:
        t1_disable_copy_and_move(Row)
    };

    void label(ICanvas& c, std::string_view str, LabelProps props = {});
    bool button(ICanvas& c, std::string_view str, ButtonProps props = {}, bool checked = false);
    void icon(ICanvas& c, TextureRect rect, TextureHandle texture = {}, IconProps props = {});
    bool iconButton(ICanvas& c, TextureRect rect, TextureHandle texture = {}, IconButtonProps props = {}, bool checked = false);

    // both return and change in_flag
    bool checkbox(ICanvas& c, bool& flag, CheckboxProps props = {});
    bool namedCheckbox(ICanvas& c, bool& flag, std::string_view str, NamedCheckboxProps props = {});
    bool iconCheckbox(ICanvas& c, bool& flag, TextureRect rect, TextureHandle texture = {}, IconCheckboxProps props = {});
    //void form(Canvas& c, std::string& str, FormProps props = {});

    // returns true if value is changed
    bool slider(ICanvas& c, float& value, SliderProps props = {});
    template<class T>
    bool slider(ICanvas& c, T& value, SliderProps props = {}) {
        const T in = value;
        float fValue = float(value);
        slider(c, fValue, props);
        value = T(fValue);
        return value != in;
    }

    //void sliderWithform(Canvas& c, int& value, int min, int max, SliderWithFormProps props = {});
}
