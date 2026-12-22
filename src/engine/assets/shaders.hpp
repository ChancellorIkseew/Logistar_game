#pragma once
#include <optional>
#include "engine/render/shader_program.hpp"

class Shaders {
public:
    std::optional<ShaderProgram> base;
    std::optional<ShaderProgram> lighting;
    std::optional<ShaderProgram> star;
    std::optional<ShaderProgram> ui;
    std::optional<ShaderProgram> uiOneChannel;
    std::optional<ShaderProgram> vectorFont;
};
