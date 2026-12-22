#include "shader_program.hpp"
//
#include <utility>
#include "gl_backend.hpp"

ShaderProgram::ShaderProgram(const fs::path vertexPath, const fs::path fragmentPath, const Pipeline pipeline) :
    pipeline(pipeline), handle(gl::createShader(vertexPath, fragmentPath)) {}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept {
    std::swap(handle, other.handle);
    std::swap(pipeline, other.pipeline);
    return *this;
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept {
    std::swap(handle, other.handle);
    std::swap(pipeline, other.pipeline);
}

ShaderProgram::~ShaderProgram() {
    gl::destroyShader(handle);
}
