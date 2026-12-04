#pragma once
#include <filesystem>
#include "image.hpp"

namespace png {
    Image load(const std::filesystem::path& path);
    bool save(const std::filesystem::path& path, const Image& image);
}
