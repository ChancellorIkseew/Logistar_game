#pragma once
#include <unordered_map>
#include "engine/window/input/key.hpp"
#include "engine/custom_stl/string.hpp"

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
    static std::unordered_map<String, Binding> bindings;
public:
    static const std::unordered_map<String, Binding>& getBindings() { return bindings; }
    static void writeBindings();
    static void readBindings();
    static void rebind(const String& bindName, const Binding binding);
    static void addBinding(const String& bindName, const String& keyName);
    static void initDefaults();
    static void update(const Input& input);

    static bool active(const String& bindName);
    static bool jactive(const String& bindName);
    static bool released(const String& bindName);
    static bool jactiveOrRepeated(const String& bindName);
};
