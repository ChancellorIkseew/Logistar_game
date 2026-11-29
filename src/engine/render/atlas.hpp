#pragma once
#include <filesystem>
#include "config.hpp"
#include "engine/coords/pixel_coord.hpp"
#include "image.hpp"
#include "texture_rect.hpp"
#include "load_png.hpp"
#include "engine/custom_stl/string.hpp"
#include "engine/custom_stl/string_hash.hpp"
#include "engine/custom_stl/flat_hash_map.h"

class Renderer;

class Atlas {
    PixelCoord size;
    FlatHashMap<String, TextureRect> atlas;
    FlatHashMap<String, Image> temporarySurfaces;
public:
    Atlas() = default;
    //
    void clear();
    void build(Renderer& renderer);
    void addTexture(const std::filesystem::path& path);
    TextureRect at(const String& name) const noexcept;
    PixelCoord getSize() const noexcept { return size; }
private:
    t1_disable_copy_and_move(Atlas)
};
