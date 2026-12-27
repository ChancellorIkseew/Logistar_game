#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
#include <vector>

namespace io {
    namespace fs = std::filesystem;
    enum class Log : uint8_t { only_error, error_and_success };
    std::string readTextFile(const fs::path& path, Log log = Log::error_and_success);
    std::vector<uint8_t> readBinFile(const fs::path& path, Log log = Log::error_and_success);
    bool writeTextFile(const fs::path& path, std::string_view text, Log log = Log::error_and_success);
    bool writeBinFile(const fs::path& path, std::span<const uint8_t> blob, Log log = Log::error_and_success);
}
