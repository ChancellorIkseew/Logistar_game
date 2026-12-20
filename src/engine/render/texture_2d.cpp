#include "texture_2d.hpp"
//
#include "renderer.hpp"
#include "render_backend.hpp"

Texture2D::Texture2D(const Image& image, ScaleMode scaleMode, WrapMode wrapMode, float maxAnisotropy) :
    Texture2D(image, scaleMode, scaleMode, wrapMode, maxAnisotropy) {}

Texture2D::Texture2D(const Image& image, ScaleMode minFilter,
    ScaleMode magFilter, WrapMode wrapMode, float maxAnisotropy) :
    handle(Renderer::getBackend().createTexture(image, minFilter, magFilter, wrapMode, maxAnisotropy)) {}

Texture2D::~Texture2D() {
    if (handle != 0)
        Renderer::getBackend().destroyTexture(handle);
}
