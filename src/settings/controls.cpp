#include "controls.hpp"
//
#include <SDL3/SDL_keyboard.h>
#include <array>
#include "engine/debug/logger.hpp"
#include "engine/io/parser/tin_parser.hpp"
#include "engine/window/input/input.hpp"

constexpr std::array <std::string_view, 6> MOUSE_CODES{ "_", "LMB", "MidMB", "RMB", "Mouse_4", "Mouse_5" };
static std::filesystem::path controls = "controls.tin";
static debug::Logger logger("controls");
std::unordered_map<std::string, Binding> Controls::bindings;

static Key getKeyByName(const std::string& keyName) {
    for (int code = 0; code < MOUSE_CODES.size(); ++code) {
        if (keyName == MOUSE_CODES[code])
            return Key(int(Key::mouse_begin) + code);
    }
    return Key(SDL_GetScancodeFromName(keyName.c_str()));
}

std::string_view Controls::getKeyName(const Key key) {
    if (key > Key::mouse_begin && key < Key::mouse_end)
        return MOUSE_CODES[int(key) - int(Key::mouse_begin)];
    if (key > Key::keyboard_begin && key < Key::keyboard_end)
        return SDL_GetScancodeName(SDL_Scancode(key));
    return "unknown";
}

void Controls::rebind(const std::string& bindName, const Binding binding) {
    bindings.insert_or_assign(bindName, binding);
}

void Controls::writeBindings() {
    tin::Data data;
    for (const auto& [bindName, binding] : bindings) {
        data.emplace(bindName, std::string(getKeyName(binding.key)));
    }
    tin::write(controls, data);
}

void Controls::readBindings() {
    initDefaults();
    tin::Data data = tin::read(controls);
    if (data.empty()) {
        writeBindings();
        logger.info("Saved file with default controls. File: {}", controls.string());
        return;
    }
    for (const auto& [bindName, keyName] : data) {
        rebind(bindName, getKeyByName(keyName));
    }
}

void Controls::addBinding(const std::string& bindName, const std::string& keyName) {
    if (bindings.contains(bindName)) {
        logger.warning("BindName already exists. BindName : \"{}\".", bindName);
        return;
    }
    const Key key = getKeyByName(keyName);
    if (key == Key::unknown) {
        logger.error("Detected as keyboard input type. Incorrect keyName: \"{}\".", keyName);
        return;
    }
    bindings.emplace(bindName, Binding(key));
}

void Controls::update(const Input& input) {
    for (auto& [bindName, binding] : bindings) {
        binding.active = input.active(binding.key);
        binding.jactive = input.jactive(binding.key);
        binding.released = input.released(binding.key);
        binding.jactiveOrRepeated = input.jactiveOrRepeated(binding.key);
    }
}

bool Controls::active(std::string_view bindName) {
    return false;//bindings.contains(bindName) && bindings.at(bindName).active;
}
bool Controls::jactive(std::string_view bindName) {
    return false;//bindings.contains(bindName) && bindings.at(bindName).justTriggered;
}
bool Controls::released(std::string_view bindName) {
    return false;//bindings.contains(bindName) && bindings.at(bindName).released;
}
bool Controls::jactiveOrRepeated(std::string_view bindName) {
    return false;//bindings.contains(bindName) && bindings.at(bindName).justTriggeredOrRepeated;
}
