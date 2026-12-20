#pragma once
#include <cstdint>
#include <memory>
#include <optional>
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "texture_2d.hpp"
#include "texture_rect.hpp"

class RenderBackend;
class RenderGeometry;
class ShaderProgram;
struct RenderContext;
struct TextureRect;
struct Image;

class Renderer {
    static RenderBackend* currentBackend;
    std::unique_ptr<RenderBackend> m_backend;
    uintptr_t currentShaderProgram = 0;
    uintptr_t currentTexture = 0;
    std::unique_ptr<RenderGeometry> batchGeometry;
    std::optional<Texture2D> atlasTexture;
    TextureRect whiteRect = NULL_TEXTURE_RECT;
    FloatPoint viewportSize;
    bool targetLightmap = false;
    bool scissorEnabled = false;
public:
    static RenderBackend& getBackend();
    Renderer(std::unique_ptr<RenderBackend> backend, const IntPoint size);
    ~Renderer();
    //
    void setScissor(const IntPoint pos, const IntPoint size);
    void resetScissor();
    void setView(const float scale, const FloatPoint translation);
    void setShaderProgram(const ShaderProgram& shaderProgram);
    void resize(const IntPoint size);
    //
    void clear();
    void present();
    //
    void draw(const Texture2D& texture2D, const TextureRect& textureRect,
        const FloatPoint position, const FloatPoint size,
        const FloatPoint origin, const float angleRad, const uint32_t color);

    void draw(const TextureRect& textureRect,
        const FloatPoint position, const FloatPoint size,
        const FloatPoint origin = {0.f, 0.f}, const float angleRad = 0.f, const uint32_t color = 0xFF'FF'FF'FF);

    void drawRect(const FloatPoint position, const FloatPoint size,
        const FloatPoint origin, const float angleRad, const uint32_t color);

    void drawIrregularQuad(const FloatPoint p0, const FloatPoint p1,
        const FloatPoint p2, const FloatPoint p3, const uint32_t color);

    void createAtlasTexture(const Image& image);
    void setWhiteRect(const TextureRect rect) { whiteRect = rect; }
    //
    Image takeScreenshot() const;
private:
    void flush();
    t1_disable_copy_and_move(Renderer)
};
