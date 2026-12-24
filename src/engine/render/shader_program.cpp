#include "shader_program.hpp"
//
#include <utility>
#include "gl_backend.hpp"

ShaderProgram::ShaderProgram(const VShader& vertex, const FShader& fragment, const Pipeline pipeline) :
    pipeline(pipeline), handle(gl::createShaderProgram(vertex, fragment)) {}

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
    gl::destroyShaderProgram(handle);
}
