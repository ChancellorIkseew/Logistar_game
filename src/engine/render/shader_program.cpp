#include "shader_program.hpp"
//
#include <glad/glad.h>
#include "renderer.hpp"
#include "render_backend.hpp"

extern const Blend blend::ONE = Blend(GL_ONE);
extern const Blend blend::SRC_ALPHA = Blend(GL_SRC_ALPHA);
extern const Blend blend::ONE_MINUS_SRC_ALPHA = Blend(GL_ONE_MINUS_SRC_ALPHA);
extern const Blend blend::ONE_MINUS_SRC_COLOR = Blend(GL_ONE_MINUS_SRC_COLOR);

ShaderProgram::ShaderProgram(const fs::path vertexPath, const fs::path fragmentPath, const Pipeline pipeline) :
    pipeline(pipeline), handle(Renderer::getBackend().createProgram(vertexPath, fragmentPath, pipeline)) {}

ShaderProgram::~ShaderProgram() {
    if (handle != 0)
        Renderer::getBackend().destroyProgram(handle);
}
