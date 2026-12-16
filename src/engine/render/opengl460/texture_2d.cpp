#ifdef RB_OPENGL460
#include "engine/render/texture_2d.hpp"
//
#include <bit>
#include <glad/glad.h>
#include "engine/math/math.hpp"
#include "engine/render/image.hpp"

static constexpr GLenum toGLMinFilter(ScaleMode mode) noexcept {
    switch (mode) {
    case ScaleMode::nearest:            return GL_NEAREST;
    case ScaleMode::nearest_hard_mip:   return GL_NEAREST_MIPMAP_NEAREST;
    case ScaleMode::nearest_smooth_mip: return GL_NEAREST_MIPMAP_LINEAR;
    case ScaleMode::linear:             return GL_LINEAR;
    case ScaleMode::linear_hard_mip:    return GL_LINEAR_MIPMAP_NEAREST;
    case ScaleMode::linear_smooth_mip:
    case ScaleMode::anisotropic:        return GL_LINEAR_MIPMAP_LINEAR;
    }
    return GL_NEAREST;
}

static constexpr GLenum toGLMagFilter(ScaleMode mode) noexcept {
    switch (mode) {
    case ScaleMode::nearest:
    case ScaleMode::nearest_hard_mip:
    case ScaleMode::nearest_smooth_mip:
        return GL_NEAREST;
    default:
        return GL_LINEAR;
    }
}

static constexpr bool usesMipmaps(ScaleMode mode) noexcept {
    return mode != ScaleMode::nearest && mode != ScaleMode::linear;
}
static constexpr bool usesAnisotropy(ScaleMode min, ScaleMode mag) noexcept {
    return min == ScaleMode::anisotropic || mag == ScaleMode::anisotropic;
}

static constexpr GLenum toGLWrapMode(WrapMode mode) noexcept {
    switch (mode) {
    case WrapMode::repeat:          return GL_REPEAT;
    case WrapMode::clamp_to_edge:   return GL_CLAMP_TO_EDGE;
    case WrapMode::mirrored_repeat: return GL_MIRRORED_REPEAT;
    case WrapMode::clamp_to_border: return GL_CLAMP_TO_BORDER;
    }
    return GL_CLAMP_TO_EDGE;
}

static constexpr GLenum internalFormatForChannels(int channels) noexcept {
    switch (channels) {
    case 1:  return GL_R8;
    case 2:  return GL_RG8;
    case 3:  return GL_RGB8;
    default: return GL_RGBA8;
    }
}

static constexpr GLenum formatForChannels(int channels) noexcept {
    switch (channels) {
    case 1:  return GL_RED;
    case 2:  return GL_RG;
    case 3:  return GL_RGB;
    default: return GL_RGBA;
    }
}

static constexpr GLsizei calcMipLevels(int width, int height) noexcept {
    const unsigned int maxDim = static_cast<unsigned int>(mh::max(width, height));
    return maxDim > 0 ? static_cast<GLsizei>(std::bit_width(maxDim)) : 1;
}

Texture2D::Texture2D(const Image& image, ScaleMode scaleMode, WrapMode wrapMode, float maxAnisotropy) :
    Texture2D(image, scaleMode, scaleMode, wrapMode, maxAnisotropy) {}

Texture2D::Texture2D(const Image& image, ScaleMode minFilter,
    ScaleMode magFilter, WrapMode wrapMode, float maxAnisotropy) {
    GLuint textureID = GLuint(m_handle.value);
    constexpr GLsizei TEXTURES_COUNT = 1;
    glCreateTextures(GL_TEXTURE_2D, TEXTURES_COUNT, &textureID);
    m_handle.value = textureID;
    //
    const bool hasMipmaps = usesMipmaps(minFilter);
    const bool hasAnisotropy = usesAnisotropy(minFilter, magFilter);
    //
    const GLenum internalFormat = internalFormatForChannels(image.channels);
    const GLenum format = formatForChannels(image.channels);
    const GLsizei mipLevels = hasMipmaps ? calcMipLevels(image.width, image.height) : 1;
    //
    glTextureStorage2D(textureID, mipLevels, internalFormat, image.width, image.height);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    //
    constexpr GLint BASE_MIPMAP_LEVEL = 0;
    constexpr GLint OFFSET_X = 0;
    constexpr GLint OFFSET_Y = 0;
    glTextureSubImage2D(textureID, BASE_MIPMAP_LEVEL, OFFSET_X, OFFSET_Y,
        image.width, image.height, format, GL_UNSIGNED_BYTE, image.data.data());
    if (hasMipmaps)
        glGenerateTextureMipmap(textureID);
    glTextureParameteri(textureID, GL_TEXTURE_MIN_FILTER, toGLMinFilter(minFilter));
    glTextureParameteri(textureID, GL_TEXTURE_MAG_FILTER, toGLMagFilter(magFilter));
    glTextureParameteri(textureID, GL_TEXTURE_WRAP_S, toGLWrapMode(wrapMode));
    glTextureParameteri(textureID, GL_TEXTURE_WRAP_T, toGLWrapMode(wrapMode));
    //
    if (usesAnisotropy(minFilter, magFilter) && maxAnisotropy > 1.f) {
        GLfloat hwMaxAnisotropy = 1.f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &hwMaxAnisotropy);
        const GLfloat appliedAnisotropy = std::min(maxAnisotropy, hwMaxAnisotropy);
        glTextureParameterf(textureID, GL_TEXTURE_MAX_ANISOTROPY, appliedAnisotropy);
    }
}

Texture2D::~Texture2D() {
    GLuint textureID = GLuint(m_handle.value);
    if (textureID != 0)
        glDeleteTextures(1, &textureID);
}
#endif
