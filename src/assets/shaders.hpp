#pragma once
#include "engine/render/shader_program.hpp"

struct Shaders {
    ShaderProgram base;
    ShaderProgram lighting;
    ShaderProgram star;
    ShaderProgram ui;
    ShaderProgram uiOneChannel;
};
