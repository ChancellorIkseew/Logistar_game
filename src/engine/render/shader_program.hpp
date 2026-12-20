#pragma once
#include <cstdint>
#include <filesystem>
#include "config.hpp"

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

namespace fs = std::filesystem;

class ShaderProgram {
    Pipeline pipeline;
    uintptr_t handle = 0;
public:
    ShaderProgram(const fs::path vertexPath, const fs::path fragmentPath, const Pipeline pipeline);
    ~ShaderProgram();
    //
    uintptr_t getHandle() const noexcept { return handle; }
    Pipeline getPipeline() const noexcept { return pipeline; }
private:
    t1_disable_copy_and_move(ShaderProgram)
};
