#pragma once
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
    unsigned int handle = 0;
public:
    Texture2D() = default;
    Texture2D(const Image& image, ScaleMode scaleMode = ScaleMode::nearest,
        WrapMode wrapMode = WrapMode::repeat, float maxAnisotropy = 16.f);
    Texture2D(const Image& image, ScaleMode minFilter, ScaleMode magFilter,
        WrapMode wrapMode, float maxAnisotropy);
    Texture2D& operator=(Texture2D&& other) noexcept;
    Texture2D(Texture2D&& other) noexcept;
    ~Texture2D();
    //
    unsigned int getHandle() const noexcept { return handle; }
private:
    t1_disable_copy(Texture2D)
};
