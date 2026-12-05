#pragma once
#include <format>
#include <string_view>

struct Localization {
    static void load(std::string_view langName);
    static std::string_view get(std::string_view key);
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
