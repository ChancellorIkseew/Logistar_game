#include "shader.hpp"
//
#include <utility>
#include "gl_backend.hpp"

VShader::VShader(const std::filesystem::path& path) : shader(path, GL_VERTEX_SHADER) {}
FShader::FShader(const std::filesystem::path& path) : shader(path, GL_FRAGMENT_SHADER) {}

Shader::Shader(const std::filesystem::path& path, const unsigned int type) :
    handle(gl::createShader(type, path)), name(path.stem().string()) {}

Shader& Shader::operator=(Shader&& other) noexcept {
    std::swap(handle, other.handle);
    return *this;
}

Shader::Shader(Shader&& other) noexcept {
    std::swap(handle, other.handle);
}

Shader::~Shader() {
    gl::destroyShader(handle);
}
