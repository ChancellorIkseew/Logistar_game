#pragma once
#include <optional>
#include "engine/render/shader_program.hpp"

class Shaders {
public:
    Shader base;
    Shader lighting;
    Shader star;
    Shader ui;
    Shader uiOneChannel;
};
