#pragma once
#include <cstdint>
#include "config.hpp"

struct Image;

enum class ScaleMode {
    nearest,
    nearest_hard_mip,
    nearest_smooth_mip,
    linear,
    linear_hard_mip,
    linear_smooth_mip,
    anisotropic
};

enum class WrapMode {
    repeat,
    clamp_to_edge,
    mirrored_repeat,
    clamp_to_border
};

struct TextureHandle {
    unsigned int v = 0;
    constexpr bool operator==(TextureHandle other) const noexcept {
        return v == other.v;
    }
};
