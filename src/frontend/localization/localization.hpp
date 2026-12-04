#pragma once
#include <format>
#include <string>
#include <string_view>
#include "engine/custom_stl/flat_hash_map.hpp"
#include "engine/custom_stl/string_hash.hpp"

struct Localization {
    using MapType = FlatHashMap<String, std::string>;
    static void load(MapType&& dictionary);
    static std::string_view get(std::string_view key);
    //static std::string_view formatKey(std::string_view key, std::format_args args);
    static std::string_view formatNoAlloc(std::string_view fmt, std::format_args args);
};

std::string_view tr(std::string_view key);

template <class... Args>
inline std::string_view tr(std::string_view key, Args&&... args) {
    return Localization::formatNoAlloc(tr(key), std::make_format_args(args...));
}

template <class... Args>
inline std::string_view fmt(std::string_view fmt, Args&&... args) {
    return Localization::formatNoAlloc(fmt, std::make_format_args(args...));
}
