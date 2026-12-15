#pragma once
#include <cstdint>

struct BufferHandle {
    uint64_t value = 0;
    constexpr bool operator==(const BufferHandle&) const = default;
};

struct TextureHandle {
    uint64_t value = 0;
    constexpr bool operator==(const TextureHandle&) const = default;
};

struct ShaderHandle {
    uint64_t value = 0;
    constexpr bool operator==(const ShaderHandle&) const = default;
};

struct RenderTargetHandle {
    uint64_t value = 0;
    constexpr bool operator==(const RenderTargetHandle&) const = default;
};

enum class PixelFormat : uint8_t {
    rgba8,
    rgb8,
    bgra8,
};

enum class BlendFactor : uint8_t {
    zero,
    one,
    src_alpha,
    one_minus_src_alpha,
};
