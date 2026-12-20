#pragma once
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
};

namespace fs = std::filesystem;

class ShaderProgram {
    Pipeline pipeline;
    unsigned int programID = 0;
public:
    ShaderProgram(const fs::path vertexPath, const fs::path fragmentPath, const Pipeline pipeline);
    ~ShaderProgram();
    //
    unsigned int getID() const { return programID; }
    Pipeline getPipeline() const { return pipeline; }
private:
    t1_disable_copy_and_move(ShaderProgram)
};
