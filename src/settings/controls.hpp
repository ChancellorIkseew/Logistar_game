#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include "engine/window/input/key.hpp"

class Input;

struct Binding {
    Key key = Key::unknown;
    bool active = false;
    bool jactive = false;
    bool released = false;
    bool jactiveOrRepeated = false;
    constexpr Binding(const Key key) : key(key) {}
};

class Controls {
    static std::unordered_map<std::string, Binding> bindings;
public:
    static const std::unordered_map<std::string, Binding>& getBindings() { return bindings; }
    static std::string_view getKeyName(const Key key);
    static void writeBindings();
    static void readBindings();
    static void rebind(const std::string& bindName, const Binding binding);
    static void addBinding(const std::string& bindName, const std::string& keyName);
    static void initDefaults();
    static void update(const Input& input);

    static bool active(std::string_view bindName);
    static bool jactive(std::string_view bindName);
    static bool released(std::string_view bindName);
    static bool jactiveOrRepeated(std::string_view bindName);
};
