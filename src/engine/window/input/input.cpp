#include "input.hpp"
//
#include <array>
#include <SDL3/SDL_clipboard.h>
#include <SDL3/SDL_events.h>
#include "engine/custom_stl/string.hpp"

void Input::update(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_WHEEL) {
        if (event.wheel.y < 0.0f)
            mouseWheelScroll = MouseWheelScroll::up;
        else if (event.wheel.y > 0.0f)
            mouseWheelScroll = MouseWheelScroll::down;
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

    constexpr int KEYBOARD = int(Key::keyboard_begin);
    constexpr int MOUSE = int(Key::mouse_begin);

    int code = int(Key::unknown);
    bool pressed = false;
    bool repeated = false;
    uint8_t clicks = 0;

    if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
        code = KEYBOARD + event.key.scancode;
        if (Key(code) < Key::keyboard_begin || Key(code) > Key::keyboard_end)
            return;
        pressed = event.key.down;
        repeated = event.key.repeat;
        clicks = 1;
    }
    else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        code = MOUSE + event.button.button;
        if (Key(code) < Key::mouse_btns_begin || Key(code) > Key::mouse_btns_end)
            return;
        pressed = event.button.down;
        clicks = event.button.clicks;
    }
    else {
        return;
    }

    uint8_t& st = keyStates[code].state;
    const bool wasActive = (st & KeyState::ACTIVE) != 0;
    if (pressed) {
        lastKeyPressed = Key(code);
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
    mouseDelta = FloatPoint(0, 0);
    textEntered.clear();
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

constexpr std::array<const char*, 8> MOUSE_CODES{ "", "LMB", "MidMB", "RMB",
    "Mouse_4", "Mouse_5", "Mouse_6", "Mouse_7" };
static_assert(int(Key::unknown) == SDL_SCANCODE_UNKNOWN);

std::string_view keymap::getKeyName(const Key key) {
    if (key >= Key::mouse_begin && key <= Key::mouse_end)
        return MOUSE_CODES[int(key) - int(Key::mouse_begin)];
    if (key >= Key::keyboard_begin && key <= Key::keyboard_end)
        return SDL_GetScancodeName(SDL_Scancode(key));
    return ""; //empty, same with SDL
}

Key keymap::getKeyByName(const std::string_view name) {
    for (int code = 1; code < MOUSE_CODES.size(); ++code) {
        if (name == MOUSE_CODES[code])
            return Key(int(Key::mouse_begin) + code);
    } // mb create own keys list later instead of SDL
    return Key(SDL_GetScancodeFromName(String(name).c_str()));
}
