#include "input.hpp"
//
#include <array>
#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_events.h>
#include "engine/custom_stl/string.hpp"

static constexpr Key operator+(Key a, Key b) { return Key(int(a) + int(b)); };

void Input::triggerWheel(const Key key) {
    uint8_t& st = keyStates[int(key)].state;
    lastKeyPressed = key;
    if (st & KeyState::RELEASED) {
        st &= ~KeyState::RELEASED;
        st |= KeyState::REPEATED;
    }
    else if (!(st & KeyState::ACTIVE)) {
        st |= KeyState::JACTIVE;
    }
    st |= KeyState::ACTIVE;
}

void Input::update(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_WHEEL) {
        const FloatPoint delta(event.wheel.x, event.wheel.y);
        const float dir = (event.wheel.direction == SDL_MOUSEWHEEL_NORMAL) ? 1.f : -1.f;
        mouseWheelScroll += delta * dir;
        if (delta.y > 0.0f) triggerWheel(Key::mouse_wh_up);
        if (delta.y < 0.0f) triggerWheel(Key::mouse_wh_down);
        if (delta.x > 0.0f) triggerWheel(Key::mouse_wh_right);
        if (delta.x < 0.0f) triggerWheel(Key::mouse_wh_left);
        return;
    }
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        mousePos = FloatPoint(event.motion.x, event.motion.y);
        mouseDelta += FloatPoint(event.motion.xrel, event.motion.yrel);
        return;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT) {
        textEntered.append(event.text.text);
        return;
    }

    Key key = Key::unknown;
    bool pressed = false;
    bool repeated = false;
    uint8_t clicks = 0;

    if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
        key = Key::keyboard_begin + Key(event.key.scancode);
        if (!keymap::isKeyboard(key))
            return;
        pressed = event.key.down;
        repeated = event.key.repeat;
        clicks = 1;
    }
    else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        key = Key::mouse_btns_begin + Key(event.button.button - 1);
        if (!keymap::isMouseBtn(key))
            return;
        pressed = event.button.down;
        clicks = event.button.clicks;
    }
    else {
        return;
    }

    uint8_t& st = keyStates[int(key)].state;
    const bool wasActive = (st & KeyState::ACTIVE) != 0;
    if (pressed) {
        lastKeyPressed = key;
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
    mouseWheelScroll = FloatPoint(0, 0);
    mouseDelta = FloatPoint(0, 0);
    textEntered.clear();
    lastKeyPressed = Key::unknown;

    constexpr std::array<Key, 4> WHEEL_KEYS = {
        Key::mouse_wh_up, Key::mouse_wh_down, Key::mouse_wh_left, Key::mouse_wh_right };
    for (const Key key : WHEEL_KEYS) {
        uint8_t& st = keyStates[int(key)].state;
        if (st & KeyState::ACTIVE) {
            st &= ~KeyState::ACTIVE;
            st |= KeyState::RELEASED;
        }
    }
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
bool Input::doubleClicked(const Key key) const noexcept {
    return (keyStates[int(key)].state & KeyState::DOUBLED) != 0;
}

std::string Input::getClipboardText() {
    struct SdlText {
        char* raw;
        ~SdlText() { SDL_free(raw); }
    };
    const SdlText text(SDL_GetClipboardText());
    return std::string(text.raw ? text.raw : "");
}
bool Input::setClipboardText(const std::string& text) {
    return SDL_SetClipboardText(text.c_str());
}

constexpr std::array<const char*, 11> MOUSE_CODES{
    "LMB", "MidMB", "RMB", "Mouse_4", "Mouse_5", "Mouse_6", "Mouse_7",
    "Mouse_wh_up", "Mouse_wh_down", "Mouse_wh_left", "Mouse_wh_right" };
static_assert(int(Key::unknown) == SDL_SCANCODE_UNKNOWN);

std::string_view keymap::getKeyName(const Key key) {
    if (isMouseBtn(key) || isMouseWheel(key))
        return MOUSE_CODES[int(key) - int(Key::mouse_begin)];
    return SDL_GetScancodeName(SDL_Scancode(key));
}

Key keymap::getKeyByName(const std::string_view name) {
    for (int code = 0; code < MOUSE_CODES.size(); ++code) {
        if (name == MOUSE_CODES[code])
            return Key::mouse_begin + Key(code);
    } // mb create own keys list later instead of SDL
    return Key(SDL_GetScancodeFromName(String(name).c_str()));
}
