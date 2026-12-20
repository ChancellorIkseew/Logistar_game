#pragma once
#include <cstdint>
#include <memory>
#include <optional>
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "texture_2d.hpp"
#include "texture_rect.hpp"
#include "shader_program.hpp"

class RenderBackend;
class RenderGeometry;
struct RenderContext;
struct Shader;
struct TextureRect;
struct Image;

class Renderer {
    std::unique_ptr<RenderBackend> m_backend;
    ShaderHandle currentShader;
    TextureHandle currentTexture;
    TextureHandle atlasTexture;
    std::unique_ptr<RenderGeometry> batchGeometry;
    TextureRect whiteRect = NULL_TEXTURE_RECT;
    FloatPoint viewportSize;
    bool targetLightmap = false;
    bool scissorEnabled = false;
public:
    Renderer(std::unique_ptr<RenderBackend> backend, const IntPoint size);
    ~Renderer();
    RenderBackend& getBackend() { return *m_backend; }
    //
    void setScissor(const IntPoint pos, const IntPoint size);
    void resetScissor();
    void setView(const float scale, const FloatPoint translation);
    void setShader(const Shader handle);
    void resize(const IntPoint size);
    //
    void clear();
    void present();
    //
    void draw(const TextureHandle texture, const TextureRect& textureRect,
        const FloatPoint position, const FloatPoint size,
        const FloatPoint origin, const float angleRad, const uint32_t color);

    void draw(const TextureRect& textureRect,
        const FloatPoint position, const FloatPoint size,
        const FloatPoint origin = {0.f, 0.f}, const float angleRad = 0.f, const uint32_t color = 0xFF'FF'FF'FF);

    void drawRect(const FloatPoint position, const FloatPoint size,
        const FloatPoint origin, const float angleRad, const uint32_t color);

    void drawIrregularQuad(const FloatPoint p0, const FloatPoint p1,
        const FloatPoint p2, const FloatPoint p3, const uint32_t color);

    void setAtlasTexture(const TextureHandle handle) { atlasTexture = handle; }
    void setWhiteRect(const TextureRect rect) { whiteRect = rect; }
    //
    Image takeScreenshot() const;
    //
    TextureHandle createTexture(const Image& image, ScaleMode scaleMode = ScaleMode::nearest,
        WrapMode wrapMode = WrapMode::repeat, float maxAnisotropy = 16.f);
    TextureHandle createTexture(const Image& image, ScaleMode minFilter, ScaleMode magFilter,
        WrapMode wrapMode, float maxAnisotropy);
private:
    void flush();
    t1_disable_copy_and_move(Renderer)
};
