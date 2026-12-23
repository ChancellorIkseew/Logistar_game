#include "renderer.hpp"
//
#include <SDL3/SDL_video.h>
#include <optional>
#include "image.hpp"
#include "gl_backend.hpp"
#include "render_geometry.hpp"

struct Renderer::Impl {
    std::optional<Texture2D> atlasTexture;
    GLuint currentShader;
    GLuint currentTexture;
    SDL_GLContext glContext;
    GLBackend backend;
    RenderGeometry batchGeometry;

    Impl(SDL_Window* sdlWindow, IntPoint size) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        glContext = SDL_GL_CreateContext(sdlWindow);
        backend.init(size);
    }
    ~Impl() {
        if (glContext) SDL_GL_DestroyContext(glContext);
    }
    void flush() {
        if (batchGeometry.empty())
            return;
        backend.drawSprites(batchGeometry.data(), batchGeometry.spriteCount());
        batchGeometry.clear();
    }
    void prepareDraw(const Texture2D& texture2D) {
        if (texture2D.getHandle() == currentTexture && !batchGeometry.full())
            return;
        flush();
        currentTexture = texture2D.getHandle();
        backend.setTexture(currentTexture);
    }
};

Renderer::~Renderer() = default;
Renderer::Renderer(SDL_Window* sdlWindow, const IntPoint size) :
    viewportSize(mh::toFloat(size)), impl(std::make_unique<Renderer::Impl>(sdlWindow, size)) {}

void Renderer::setVSyncMode(const VSyncMode mode) {
    SDL_GL_SetSwapInterval(mode);
}

void Renderer::setScissor(const IntPoint pos, const IntPoint size) {
    impl->flush();
    impl->backend.setScissor(pos, size);
}

void Renderer::resetScissor() {
    impl->flush();
    impl->backend.resetScissor();
}

void Renderer::setShaderProgram(const ShaderProgram& shaderProgram) {
    const Pipeline pipeline = shaderProgram.getPipeline();
    const unsigned int handle = shaderProgram.getHandle();
    if (pipeline.useLightmap != targetLightmap) {
        impl->flush();
        targetLightmap = pipeline.useLightmap;
        impl->backend.setRenderTarget(targetLightmap ? RenderTarget::lightmap : RenderTarget::screen);
        impl->currentTexture = 0;
    }

    if (handle != impl->currentShader) {
        impl->flush();
        impl->currentShader = handle;
    }
    impl->backend.setShader(handle, pipeline.srcBlend.v, pipeline.dstBlend.v);
}

void Renderer::setView(const float scale, const FloatPoint translation) {
    impl->flush();
    float view[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    view[0] = (2.0f * scale) / viewportSize.x;
    view[5] = (-2.0f * scale) / viewportSize.y;
    view[10] = -1.0f;

    view[12] = -1.0f + (-2.0f * translation.x / viewportSize.x) * scale;
    view[13] =  1.0f - (-2.0f * translation.y / viewportSize.y) * scale;

    impl->backend.setView(view);
}

void Renderer::setTime(const float seconds) {
    impl->backend.setTime(seconds);
}

void Renderer::clear() {
    targetLightmap = false;
    impl->backend.beginFrame();
}

void Renderer::present(SDL_Window* sdlWindow) {
    impl->flush();
    SDL_GL_SwapWindow(sdlWindow);
}

void Renderer::resize(const IntPoint size) {
    impl->flush();
    viewportSize = FloatPoint(size.x, size.y);
    impl->backend.resize(size);
}

void Renderer::draw(const Texture2D& texture2D, const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color)
{
    impl->prepareDraw(texture2D);
    impl->batchGeometry.addQuad(textureRect, position, size, origin, angleRad, color);
}

void Renderer::draw(const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color)
{
    draw(*impl->atlasTexture, textureRect, position, size, origin, angleRad, color);
}

void Renderer::drawRect(const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color)
{
    draw(*impl->atlasTexture, whiteRect, position, size, origin, angleRad, color);
}

void Renderer::drawIrregularQuad(const FloatPoint p0, const FloatPoint p1,
    const FloatPoint p2, const FloatPoint p3, const uint32_t color) {
    impl->prepareDraw(*impl->atlasTexture);
    impl->batchGeometry.addIrregularQuad(whiteRect, p0, p1, p2, p3, color);
}

void Renderer::createAtlasTexture(const Image& image) {
    if (image.valid()) impl->atlasTexture.emplace(image);
}

Image Renderer::takeScreenshot() const {
    return impl->backend.readPixels();
}
