#pragma once

struct Blend {
    using T = unsigned int;
    T v;
    explicit consteval Blend(T val) : v(val) {}
};

namespace blend {
    extern const Blend ONE;
    extern const Blend SRC_ALPHA;
    extern const Blend ONE_MINUS_SRC_ALPHA;
    extern const Blend ONE_MINUS_SRC_COLOR;
}

struct Pipeline {
    Blend srcBlend = blend::SRC_ALPHA;
    Blend dstBlend = blend::ONE_MINUS_SRC_ALPHA;
    bool useLightmap = false;

    constexpr Pipeline() = default;
    constexpr Pipeline(const Blend src, const Blend dst, const bool lightmap) :
        srcBlend(src), dstBlend(dst), useLightmap(lightmap) {}
};

struct ShaderHandle {
    unsigned int v = 0;
    constexpr bool operator==(ShaderHandle other) const noexcept {
        return v == other.v;
    }
};

struct Shader {
    ShaderHandle handle;
    Pipeline pipeline;
};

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
