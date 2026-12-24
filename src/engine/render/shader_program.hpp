#pragma once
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
};

class VShader;
class FShader;

class ShaderProgram {
    Pipeline pipeline;
    unsigned int handle = 0;
public:
    ShaderProgram() = default;
    ShaderProgram(const VShader& vertex, const FShader& fragment, const Pipeline pipeline);
    ShaderProgram& operator=(ShaderProgram&& other) noexcept;
    ShaderProgram(ShaderProgram&& other) noexcept;
    ~ShaderProgram();
    //
    unsigned int getHandle() const { return handle; }
    Pipeline getPipeline() const { return pipeline; }
private:
    t1_disable_copy(ShaderProgram)
};
