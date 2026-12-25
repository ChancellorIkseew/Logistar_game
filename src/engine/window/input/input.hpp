#pragma once
#include <string_view>
#include "config.hpp"
#include "key.hpp"
#include "engine/math/float_point.hpp"

struct SDL_Window;
union SDL_Event;
class Window;

class Input {
    std::string_view textEntered;
    FloatPoint mouseCoord;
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
    FloatPoint getMouseCoord() const { return mouseCoord; }
    ///@brief (none/up/down)
    MouseWheelScroll getMouseWheelScroll() const { return mouseWheelScroll; }

    ///@brief Int code and input type(keyboard/mouse) of the last key/button press.
    /// Is used for controls rebinding, but can have other usages.
    Key getLastKeyPressed() const { return lastKeyPressed; }
    std::string_view getTextEntered() const { return textEntered; }
    ///@brief start/stop checking.
    void enableTextInput(const bool flag) { textInputActive = flag; }

    KeyState getKeyState(const Key key) const noexcept { return keyStates[int(key)]; }
    bool setKeyState(const Key key, const KeyState state) noexcept;
private:
    friend Window;
    void update(const SDL_Event& event);
    void reset(SDL_Window* sdlWindow);
    t1_disable_copy_and_move(Input)
};
