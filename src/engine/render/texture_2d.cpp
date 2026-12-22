#include "texture_2d.hpp"
//
#include <utility>
#include "gl_backend.hpp"

Texture2D::Texture2D(const Image& image, ScaleMode scaleMode, WrapMode wrapMode, float maxAnisotropy) :
    Texture2D(image, scaleMode, scaleMode, wrapMode, maxAnisotropy) {}

Texture2D::Texture2D(const Image& image, ScaleMode minFilter, ScaleMode magFilter,
    WrapMode wrapMode, float maxAnisotropy) :
    handle(gl::createTexture(image, minFilter, magFilter, wrapMode, maxAnisotropy)) {}

Texture2D& Texture2D::operator=(Texture2D&& other) noexcept {
    std::swap(handle, other.handle);
    return *this;
}

Texture2D::Texture2D(Texture2D&& other) noexcept {
    std::swap(handle, other.handle);
}

Texture2D::~Texture2D() {
    gl::destroyTexture(handle);
}
