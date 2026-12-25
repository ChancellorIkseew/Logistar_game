#include "input.hpp"
//
#include <SDL3/SDL_events.h>

void Input::update(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_WHEEL) {
        if (event.wheel.y < 0.0f)
            mouseWheelScroll = MouseWheelScroll::up;
        else if (event.wheel.y > 0.0f)
            mouseWheelScroll = MouseWheelScroll::down;
        return;
    }
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        mouseCoord = FloatPoint(event.motion.x, event.motion.y);
        return;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT) {
        textEntered = event.text.text;
        return;
    }

    constexpr int KEYBOARD = int(Key::keyboard_begin);
    constexpr int MOUSE = int(Key::mouse_begin);

    int code = int(Key::unknown);
    bool pressed = false;
    bool repeated = false;
    uint8_t clicks = 0;

    if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
        code = KEYBOARD + event.key.scancode;
        pressed = event.key.down;
        repeated = event.key.repeat;
        clicks = 1;
    }
    else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        code = MOUSE + event.button.button;
        pressed = event.button.down;
        clicks = event.button.clicks;
    }
    else {
        return;
    }

    lastKeyPressed = Key(code);

    uint8_t& st = keyStates[code].state;
    const bool wasActive = (st & KeyState::ACTIVE) != 0;
    if (pressed) {
        if (!wasActive) st |= KeyState::JACTIVE;
        if (repeated)   st |= KeyState::REPEATED;
        if (clicks == 2) st |= KeyState::DOUBLED;
        st |= KeyState::ACTIVE;
    }
    else {
        if (wasActive)  st |= KeyState::RELEASED;
        st &= ~KeyState::ACTIVE;
    }
}

void Input::reset(SDL_Window* sdlWindow) {
    mouseWheelScroll = MouseWheelScroll::none;
    textEntered = "";
    lastKeyPressed = Key::unknown;
    for (KeyState& keyState : keyStates) {
        keyState.state &= ~KeyState::ONE_FRAME_FLAGS;
    }

    if (textInputActive && !SDL_TextInputActive(sdlWindow))
        SDL_StartTextInput(sdlWindow);
    else if (!textInputActive && SDL_TextInputActive(sdlWindow))
        SDL_StopTextInput(sdlWindow);
}

bool Input::active(const Key key) const noexcept {
    return (keyStates[int(key)].state & KeyState::ACTIVE) != 0;
}
bool Input::jactive(const Key key) const noexcept {
    return (keyStates[int(key)].state & KeyState::JACTIVE) != 0;
}
bool Input::released(const Key key) const noexcept {
    return (keyStates[int(key)].state & KeyState::RELEASED) != 0;
}
bool Input::jactiveOrRepeated(const Key key) const noexcept {
    return jactive(key) || repeated(key);
}
bool Input::repeated(const Key key) const noexcept {
    return (keyStates[int(key)].state & KeyState::REPEATED) != 0;
}

bool Input::setKeyState(const Key key, const KeyState state) noexcept {
    if (key > Key::unknown && key < Key::count) {
        keyStates[int(key)] = state;
        return true;
    }
    return false;
}
