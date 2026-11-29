#pragma once
#include "engine/coords/pixel_coord.hpp"
#include "engine/custom_stl/string.hpp"
#include "engine/custom_stl/string_hash.hpp"
#include "engine/custom_stl/flat_hash_map.h"
#include "engine/render/texture_rect.hpp"

namespace packer {
    PixelCoord arrangeRects(FlatHashMap<String, TextureRect>& atlas);
}
