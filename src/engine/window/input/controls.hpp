#pragma once
#include <string>
#include <string_view>
#include <unordered_map>
#include "binding.hpp"

class Controls {
    static std::unordered_map<std::string, Binding> bindings;
public:
    static const std::unordered_map<std::string, Binding>& getBindings() { return bindings; }
    static size_t countChangableBindings();
    static std::string_view getKeyName(const Binding binding);
    static void writeBindings();
    static void readBindings();
    static void rebind(const std::string& bindName, const Binding binding);
    static void addBinding(const std::string& bindName, const std::string& keyName);
};
