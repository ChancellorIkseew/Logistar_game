#pragma once
#include "engine/coords/pixel_coord.hpp"
#include "engine/custom_stl/string.hpp"
#include "engine/custom_stl/string_hash.hpp"
#include "engine/custom_stl/flat_hash_map.h"
#include "image.hpp"
#include "texture_rect.hpp"

class Renderer;

class Atlas {
    PixelCoord size;
    FlatHashMap<String, TextureRect> atlas;
    FlatHashMap<String, Image> temporarySurfaces;
public:
    Atlas() = default;
    //
    void clear();
    Image build();
    void addTexture(const String& name, const Image& image);
    TextureRect at(const String& name) const noexcept;
    PixelCoord getSize() const noexcept { return size; }
};
