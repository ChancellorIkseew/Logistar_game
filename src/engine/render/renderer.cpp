#include "renderer.hpp"
//
#include "engine/debug/logger.hpp"
#include "image.hpp"
#include "gl_backend.hpp"
#include "render_geometry.hpp"

static debug::Logger logger("renderer");

struct Renderer::Impl {
    GLBackend backend;
    RenderGeometry batchGeometry;
    Impl(IntPoint size) : backend(size) {}
    void flush() {
        if (batchGeometry.empty())
            return;
        backend.drawSprites(batchGeometry.data(), batchGeometry.spriteCount());
        batchGeometry.clear();
    }
    void prepareDraw(const TextureHandle texture, TextureHandle& currentTexture) {
        if (texture != currentTexture || batchGeometry.isFull()) {
            if (!batchGeometry.empty()) {
                backend.drawSprites(batchGeometry.data(), batchGeometry.spriteCount());
                batchGeometry.clear();
            }
            currentTexture = texture;
            backend.setTexture(currentTexture);
        }
    }
};

Renderer::~Renderer() = default;
Renderer::Renderer(std::unique_ptr<RenderBackend> backend, const IntPoint size) :
    viewportSize(FloatPoint(size.x, size.y)) {
    impl = std::make_unique<Renderer::Impl>(size);
    logger.info("Renderer created, backend: {}", impl->backend.getName());
}

RenderBackend& Renderer::getBackend() { return impl->backend; }

void Renderer::setScissor(const IntPoint pos, const IntPoint size) {
    impl->flush();
    scissorEnabled = true;
    impl->backend.setScissor(true, pos, size);
}

void Renderer::resetScissor() {
    impl->flush();
    scissorEnabled = false;
    impl->backend.setScissor(false, IntPoint(0, 0), IntPoint(0, 0));
}

void Renderer::setShader(const Shader shader) {
    const Pipeline pipeline = shader.pipeline;

    if (pipeline.useLightmap != targetLightmap) {
        impl->flush();
        targetLightmap = pipeline.useLightmap;
        impl->backend.setRenderTarget(targetLightmap ? RenderTarget::lightmap : RenderTarget::screen);
        currentTexture.v = 0;
    }

    if (shader.handle != currentShader) {
        impl->flush();
        currentShader = shader.handle;
    }
    impl->backend.setShader(shader);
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

void Renderer::clear() {
    targetLightmap = false;
    impl->backend.beginFrame();
}

void Renderer::present() {
    impl->flush();
    impl->backend.endFrame();
}

void Renderer::resize(const IntPoint size) {
    impl->flush();
    viewportSize = FloatPoint(size.x, size.y);
    impl->backend.resize(size);
}

static inline void prepareDraw(const TextureHandle texture, TextureHandle& currentTexture,
    RenderGeometry& batchGeometry, RenderBackend& backend, const bool full) {
    if (texture != currentTexture || full) {
        if (!batchGeometry.empty()) {
            backend.drawSprites(batchGeometry.data(), batchGeometry.spriteCount());
            batchGeometry.clear();
        }
        currentTexture = texture;
        backend.setTexture(currentTexture);
    }
}

void Renderer::draw(const TextureHandle texture, const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color) {
    impl->prepareDraw(texture, currentTexture);
    impl->batchGeometry.addQuad(textureRect, position, size, origin, angleRad, color);
}

void Renderer::draw(const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color) {
    draw(atlasTexture, textureRect, position, size, origin, angleRad, color);
}

void Renderer::drawRect(const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color) {
    draw(atlasTexture, whiteRect, position, size, origin, angleRad, color);
}

void Renderer::drawIrregularQuad(const FloatPoint p0, const FloatPoint p1,
    const FloatPoint p2, const FloatPoint p3, const uint32_t color) {
    impl->prepareDraw(atlasTexture, currentTexture);
    impl->batchGeometry.addIrregularQuad(whiteRect, p0, p1, p2, p3, color);
}

Image Renderer::takeScreenshot() const {
    return impl->backend.readPixels();
}

TextureHandle Renderer::createTexture(const Image& image, ScaleMode scaleMode,
    WrapMode wrapMode, float maxAnisotropy) {
    return impl->backend.createTexture(image, scaleMode, scaleMode, wrapMode, maxAnisotropy);
}

TextureHandle Renderer::createTexture(const Image& image, ScaleMode minFilter, ScaleMode magFilter,
    WrapMode wrapMode, float maxAnisotropy) {
    return impl->backend.createTexture(image, minFilter, magFilter, wrapMode, maxAnisotropy);
}
