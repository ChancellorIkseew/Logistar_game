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

class Texture2D {
    uintptr_t handle = 0;
public:
    Texture2D(const Image& image, ScaleMode scaleMode = ScaleMode::nearest,
        WrapMode wrapMode = WrapMode::repeat, float maxAnisotropy = 16.f);
    Texture2D(const Image& image, ScaleMode minFilter, ScaleMode magFilter,
        WrapMode wrapMode, float maxAnisotropy);
    ~Texture2D();
    //
    uintptr_t getHandle() const noexcept { return handle; }
private:
    t1_disable_copy(Texture2D)
};
