#include "shader_program.hpp"
//
#include "render_backend.hpp"

ShaderProgram::ShaderProgram(const fs::path vertexPath, const fs::path fragmentPath, const Pipeline pipeline) :
    pipeline(pipeline), handle(render::backend().createProgram(vertexPath, fragmentPath, pipeline)) {}

ShaderProgram::~ShaderProgram() {
    if (handle != 0)
        render::backend().destroyProgram(handle);
}
