#pragma once
#include <cstdint>
#include <memory>
#include "config.hpp"
#include "engine/math/float_point.hpp"
#include "engine/math/int_point.hpp"
#include "texture_2d.hpp"
#include "texture_rect.hpp"

class ShaderProgram;
struct Image;
struct SDL_Window;
enum VSyncMode : int { immediate = 0, synchronized = 1, adaptive = -1 };

class Renderer {
    struct Impl;
    std::unique_ptr<Impl> impl;
    TextureRect whiteRect = NULL_TEXTURE_RECT;
    FloatPoint viewportSize;
    VSyncMode vSyncMode;
    bool targetLightmap = false;
public:
    Renderer(SDL_Window* sdlWindow, const IntPoint size);
    ~Renderer();
    //
    void setVSyncMode(const VSyncMode mode);
    void setScissor(const IntPoint pos, const IntPoint size);
    void resetScissor();
    void setView(const float scale, const FloatPoint translation);
    void setTime(const float seconds);
    void setShaderProgram(const ShaderProgram& shaderProgram);
    void resize(const IntPoint size);
    //
    void clear();
    void present(SDL_Window* sdlWindow);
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
    t1_disable_copy_and_move(Renderer)
};
