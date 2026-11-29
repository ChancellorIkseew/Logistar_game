#pragma once
#include "engine/custom_stl/string.hpp"
#include "engine/custom_stl/string_hash.hpp"
#include "engine/custom_stl/flat_hash_map.h"
#include "engine/math/float_point.hpp"
#include "engine/render/texture_rect.hpp"

namespace packer {
    FloatPoint arrangeRects(FlatHashMap<String, TextureRect>& atlas);
}
