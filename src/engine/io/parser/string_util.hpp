#pragma once
#include <string_view>

namespace string_util {
    inline constexpr std::string_view getLine(std::string_view& src /*mut ref*/, const char blocker = '\n') {
        const size_t endLine = src.find_first_of(blocker);
        const std::string_view line = src.substr(0, endLine);
        if (endLine == std::string_view::npos) {
            src = {};
            return line;
        }
        src.remove_prefix(endLine + 1);
        return line;
    }
}
