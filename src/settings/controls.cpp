#include "controls.hpp"
//
#include "engine/debug/logger.hpp"
#include "engine/io/parser/tin_parser.hpp"
#include "engine/window/input/input.hpp"

static std::filesystem::path controls = "controls.tin";
static debug::Logger logger("controls");
std::unordered_map<std::string, Binding> Controls::bindings;

void Controls::rebind(const std::string& bindName, const Binding binding) {
    bindings.insert_or_assign(bindName, binding);
}

void Controls::writeBindings() {
    tin::Data data;
    for (const auto& [bindName, binding] : bindings) {
        data.emplace(bindName, std::string(input::getKeyName(binding.key)));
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
        rebind(bindName, input::getKeyByName(keyName));
    }
}

void Controls::addBinding(const std::string& bindName, const std::string& keyName) {
    if (bindings.contains(bindName)) {
        logger.warning("BindName already exists: '{}'", bindName);
        return;
    }
    const Key key = input::getKeyByName(keyName);
    if (key == Key::unknown) {
        logger.error("Unknown keyName: '{}'", keyName);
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
