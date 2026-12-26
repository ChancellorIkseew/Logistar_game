#pragma once
#include <string>
#include <string_view>
#include "config.hpp"
#include "key.hpp"
#include "engine/math/float_point.hpp"
#include "engine/custom_stl/string.hpp"

struct SDL_Window;
union SDL_Event;
class Window;

class Input {
    std::string textEntered;
    FloatPoint mousePos;
    FloatPoint mouseDelta;
    Key lastKeyPressed = Key::unknown;
    MouseWheelScroll mouseWheelScroll = MouseWheelScroll::none;
    bool textInputActive = false;
    KeyState keyStates[int(Key::count)] = {};
public:
    Input() = default;

    bool active(const Key key) const noexcept;
    ///@brief Check only short press/click.
    bool jactive(const Key key) const noexcept;
    ///@brief Check any press/click ended.
    bool released(const Key key) const noexcept;
    ///@brief Check key activity with OS timings.
    bool jactiveOrRepeated(const Key key) const noexcept;
    bool repeated(const Key key) const noexcept;

    ///@brief Coordinate in window.
    FloatPoint getMousePos() const { return mousePos; }
    ///@brief (none/up/down)
    MouseWheelScroll getMouseWheelScroll() const { return mouseWheelScroll; }
    FloatPoint getMouseDelta() const { return mouseDelta; }

    Key getLastKeyPressed() const { return lastKeyPressed; }
    std::string_view getTextEntered() const { return textEntered; }
    ///@brief start/stop checking.
    void enableTextInput(const bool flag) { textInputActive = flag; }
    std::string getClipboardText();
    bool setClipboardText(const std::string& text);

    KeyState getKeyState(const Key key) const noexcept { return keyStates[int(key)]; }
    bool setKeyState(const Key key, const KeyState state) noexcept;
private:
    friend Window;
    void update(const SDL_Event& event);
    void reset(SDL_Window* sdlWindow);
    t1_disable_copy_and_move(Input)
};

namespace input {
    String getKeyName(const Key key);
    Key getKeyByName(const String name);
}
