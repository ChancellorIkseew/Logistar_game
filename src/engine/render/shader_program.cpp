#include "shader_program.hpp"
//
#include "gl_backend.hpp"

ShaderProgram::ShaderProgram(const fs::path vertexPath, const fs::path fragmentPath, const Pipeline pipeline) :
    pipeline(pipeline), handle(gl::createShader(vertexPath, fragmentPath)) {}

ShaderProgram::~ShaderProgram() {
    gl::destroyShader(handle);
}
