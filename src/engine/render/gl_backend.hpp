#pragma once
#include <glad/glad.h>
#include "config.hpp"
#include "engine/math/math.hpp"
#include "shader.hpp"
#include "shader_program.hpp"
#include "texture_2d.hpp"

struct Image;
struct Vertex;
enum class RenderTarget { screen, lightmap };

class GLBackend {
    static constexpr GLuint SCREEN_FBO = 0;
    static constexpr GLsizei UNIFORMS_COUNT = 2;
    GLuint ubos[UNIFORMS_COUNT];
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLuint lightmapFBO = 0, lightmapTexture = 0;
    IntPoint viewportSize;
    IntPoint lightmapSize;
public:
    void init(const IntPoint size);
    GLBackend() = default;
    ~GLBackend();
    //
    void resize(const IntPoint size);
    void beginFrame();
    void setRenderTarget(const RenderTarget target);
    void setShader(const GLuint handle, const GLenum srcBlend, const GLenum dstBlend);
    void setTexture(const GLuint handle);
    void setView(const float (&matrix)[16]);
    void setTime(const float seconds);
    void setScissor(const IntPoint pos, const IntPoint size);
    void resetScissor();
    void drawSprites(const Vertex* vertices, const size_t spriteCount);
    Image readPixels() const;
    IntPoint getViewportSize() const noexcept { return viewportSize; }
private:
    void createLightmap(const IntPoint size);
    void destroyLightmap();
    t1_disable_copy_and_move(GLBackend)
};

namespace gl {
    GLuint createTexture(const Image& image, const ScaleMode minFilter,
        const ScaleMode magFilter, const WrapMode wrapMode, const float maxAnisotropy);
    GLuint createShader(const GLenum type, const std::filesystem::path& path);
    GLuint createShaderProgram(const VShader& vertex, const FShader& fragment);
    void destroyTexture(const GLuint handle);
    void destroyShader(const GLuint handle);
    void destroyShaderProgram(const GLuint handle);
}
