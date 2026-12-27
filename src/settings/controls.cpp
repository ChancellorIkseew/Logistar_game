#include "controls.hpp"
//
#include <ranges>
#include "engine/debug/logger.hpp"
#include "engine/io/parser/tin_parser.hpp"
#include "engine/window/input/input.hpp"

static std::filesystem::path controls = "controls.tin";
static debug::Logger logger("controls");
std::flat_map<String, Binding> Controls::bindings;

void Controls::rebind(const String& bindName, const Key key) {
    if (keymap::isValidForBinding(key))
        bindings.insert_or_assign(bindName, Binding(key));
}

void Controls::writeBindings() {
    tin::Data data;
    for (const auto& [bindName, binding] : bindings) {
        data.emplace(std::string(bindName), std::string(keymap::getKeyName(binding.key)));
    }
    tin::write(controls, data);
}

void Controls::readBindings() {
    initDefaults();
    tin::Data data = tin::read(controls);
    if (data.empty()) {
        writeBindings();
        logger.info("Saved file with default controls: '{}'", controls.string());
        return;
    }
    for (const auto& [bindName, keyName] : data) {
        rebind(String(bindName), keymap::getKeyByName(keyName));
    }
}

void Controls::addBinding(const String& bindName, const Key key) {
    if (bindings.contains(bindName)) {
        logger.warning("BindName already exists: '{}'", bindName);
        return;
    }
    if (!keymap::isValidForBinding(key)) {
        logger.error("Key is not valid for binding: '{}'", int(key));
        return;
    }
    bindings.emplace(bindName, Binding(key));
}

void Controls::update(const Input& input) {
    for (auto& binding : bindings | std::views::values) {
        binding.active = input.active(binding.key);
        binding.jactive = input.jactive(binding.key);
        binding.released = input.released(binding.key);
        binding.jactiveOrRepeated = input.jactiveOrRepeated(binding.key);
    }
}

bool Controls::active(const String& bindName) {
    return bindings.contains(bindName) && bindings.at(bindName).active;
}
bool Controls::jactive(const String& bindName) {
    return bindings.contains(bindName) && bindings.at(bindName).jactive;
}
bool Controls::released(const String& bindName) {
    return bindings.contains(bindName) && bindings.at(bindName).released;
}
bool Controls::jactiveOrRepeated(const String& bindName) {
    return bindings.contains(bindName) && bindings.at(bindName).jactiveOrRepeated;
}
