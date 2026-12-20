#pragma once
#include "config.hpp"
#include "render_backend.hpp"

class GLBackend final : public RenderBackend {
    static constexpr unsigned int SCREEN_FBO = 0;
    unsigned int uboView = 0;
    unsigned int vao = 0, vbo = 0, ebo = 0;
    unsigned int lightmapFBO = 0, lightmapTexture = 0;
    IntPoint viewportSize;
    IntPoint lightmapSize;
    std::vector<ShaderHandle> shaders;
    std::vector<TextureHandle> textures;
public:
    explicit GLBackend(const IntPoint size);
    ~GLBackend() final;
    //
    const char* getName() const final { return "OpenGL 4.6"; }
    void resize(const IntPoint size) final;
    void beginFrame() final;
    void endFrame() final {}
    void setRenderTarget(const RenderTarget target) final;
    void setShader(const Shader shader) final;
    void setTexture(const TextureHandle handle) final;
    void setView(const float (&matrix)[16]) final;
    void setScissor(const bool enabled, const IntPoint pos, const IntPoint size) final;
    void drawSprites(const Vertex* vertices, const size_t spriteCount) final;
    Image readPixels() final;
    TextureHandle createTexture(const Image& image, const ScaleMode minFilter,
        const ScaleMode magFilter, const WrapMode wrapMode, const float maxAnisotropy) final;
    void destroyTexture(const TextureHandle handle) final;
    Shader createShader(const std::filesystem::path& vertexPath,
        const std::filesystem::path& fragmentPath, const Pipeline& pipeline) final;
    void destroyShader(const Shader shader) final;
private:
    void createLightmap(const IntPoint size);
    void destroyLightmap();
    t1_disable_copy_and_move(GLBackend)
};
