#pragma once
#include <string>
#include <string_view>
#include "config.hpp"
#include "key.hpp"
#include "engine/math/float_point.hpp"

struct SDL_Window;
union SDL_Event;
class Window;

class Input {
    std::string textEntered;
    FloatPoint mousePos;
    FloatPoint mouseDelta;
    FloatPoint mouseWheelScroll;
    Key lastKeyPressed = Key::unknown;
    bool textInputActive = false;
    KeyState keyStates[int(Key::count)] = {};
public:
    Input() = default;

    bool active(Key key) const noexcept;
    ///@brief Check only short press/click.
    bool jactive(Key key) const noexcept;
    ///@brief Check any press/click ended.
    bool released(Key key) const noexcept;
    ///@brief Check key activity with OS timings.
    bool jactiveOrRepeated(Key key) const noexcept;
    bool repeated(Key key) const noexcept;

    FloatPoint getMousePos() const noexcept { return mousePos; }
    FloatPoint getMouseDelta() const noexcept { return mouseDelta; }
    FloatPoint getMouseWheelScroll() const noexcept { return mouseWheelScroll; }

    Key getLastKeyPressed() const noexcept { return lastKeyPressed; }
    std::string_view getTextEntered() const noexcept { return textEntered; }
    ///@brief start/stop checking.
    void enableTextInput(bool flag) noexcept { textInputActive = flag; }
    std::string getClipboardText();
    bool setClipboardText(const std::string& text);
private:
    friend Window;
    void update(const SDL_Event& event);
    void reset(SDL_Window* sdlWindow);
    void triggerWheel(Key key);
    t1_disable_copy_and_move(Input)
};

namespace keymap {
    constexpr bool isValidForBinding(Key key) noexcept {
        return  key == Key::key_kp_comma || key == Key::key_kp_equals400 ||
            (key >= Key::key_a && key <= Key::key_kp_equals) ||
            (key >= Key::key_lctrl && key <= Key::key_rgui) ||
            (key >= Key::mouse_begin && key <= Key::mouse_end);
    }
    constexpr bool isKeyboard(Key key) noexcept {
        return key >= Key::keyboard_begin && key <= Key::keyboard_end;
    }
    constexpr bool isMouseBtn(Key key) noexcept {
        return key >= Key::mouse_btns_begin && key <= Key::mouse_btns_end;
    }
    constexpr bool isMouseWheel(Key key) noexcept {
        return key >= Key::mouse_wh_up && key <= Key::mouse_wh_right;
    }
    std::string_view getKeyName(Key key);
    Key getKeyByName(std::string_view name);
}
