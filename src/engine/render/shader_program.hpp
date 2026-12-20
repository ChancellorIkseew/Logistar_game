#pragma once
#include <cstdint>
#include <filesystem>
#include "config.hpp"

enum class BlendFactor : uint8_t { zero, one, src_alpha, one_minus_src_alpha };

struct Pipeline {
    BlendFactor srcBlend = BlendFactor::src_alpha;
    BlendFactor dstBlend = BlendFactor::one_minus_src_alpha;
    bool useLightmap = false;
    // Number of samplers declared in the fragment shader (needed by SDL_GPU). Slot 0 = texture, slot 1 = lightmap.
    uint32_t fragmentSamplers = 1;
};

namespace fs = std::filesystem;

// Backend-agnostic shader program. Paths point to GLSL sources used by OpenGL.
// SDL_GPU backend looks for precompiled blobs of the same name in 'gpu' subfolder (see scripts/compile_shaders.ps1).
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
