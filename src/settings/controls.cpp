#include "controls.hpp"
//
#include "engine/debug/logger.hpp"
#include "engine/io/parser/tin_parser.hpp"
#include "engine/window/input/input.hpp"

static std::filesystem::path controls = "controls.tin";
static debug::Logger logger("controls");
std::unordered_map<String, Binding> Controls::bindings;

void Controls::rebind(const String& bindName, const Binding binding) {
    bindings.insert_or_assign(bindName, binding);
}

void Controls::writeBindings() {
    tin::Data data;
    for (const auto& [bindName, binding] : bindings) {
        data.emplace(std::string(bindName), std::string(input::getKeyName(binding.key)));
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
        rebind(String(bindName), input::getKeyByName(String(keyName)));
    }
}

void Controls::addBinding(const String& bindName, const String& keyName) {
    if (bindings.contains(bindName)) {
        logger.warning("BindName already exists: '{}'", bindName);
        return;
    }
    const Key key = input::getKeyByName(keyName);
    if (key == Key::unknown) {
        logger.error("Unknown keyName: '{}'", keyName.view());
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
