#pragma once
#include <cstdint>
#include <filesystem>
#include "config.hpp"

enum class BlendFactor : uint8_t { zero, one, src_alpha, one_minus_src_alpha };

struct Pipeline {
    BlendFactor srcBlend = BlendFactor::src_alpha;
    BlendFactor dstBlend = BlendFactor::one_minus_src_alpha;
    bool useLightmap = false;

    constexpr Pipeline() = default;
    constexpr Pipeline(const BlendFactor src, const BlendFactor dst, const bool lightmap) :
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
