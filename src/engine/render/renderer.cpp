#include "renderer.hpp"
//
#include "engine/debug/logger.hpp"
#include "image.hpp"
#include "render_backend.hpp"
#include "render_geometry.hpp"
#include "shader_program.hpp"

static debug::Logger logger("renderer");

Renderer::~Renderer() = default;
Renderer::Renderer(std::unique_ptr<RenderBackend> backend, const IntPoint size) :
    viewportSize(FloatPoint(size.x, size.y)), m_backend(std::move(backend)) {
    batchGeometry = std::make_unique<RenderGeometry>();
    logger.info("Renderer created, backend: {}", m_backend->getName());
}

void Renderer::flush() {
    if (batchGeometry->empty())
        return;
    m_backend->drawSprites(batchGeometry->data(), batchGeometry->spriteCount());
    batchGeometry->clear();
}

void Renderer::setScissor(const IntPoint pos, const IntPoint size) {
    flush();
    scissorEnabled = true;
    m_backend->setScissor(true, pos, size);
}

void Renderer::resetScissor() {
    flush();
    scissorEnabled = false;
    m_backend->setScissor(false, IntPoint(0, 0), IntPoint(0, 0));
}

void Renderer::setShader(const Shader shader) {
    const Pipeline pipeline = shader.pipeline;

    if (pipeline.useLightmap != targetLightmap) {
        flush();
        targetLightmap = pipeline.useLightmap;
        m_backend->setRenderTarget(targetLightmap ? RenderTarget::lightmap : RenderTarget::screen);
        currentTexture.v = 0;
    }

    if (shader.handle != currentShader) {
        flush();
        currentShader = shader.handle;
    }
    m_backend->setShader(shader);
}

void Renderer::setView(const float scale, const FloatPoint translation) {
    flush();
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

    m_backend->setView(view);
}

void Renderer::clear() {
    targetLightmap = false;
    m_backend->beginFrame();
}

void Renderer::present() {
    flush();
    m_backend->endFrame();
}

void Renderer::resize(const IntPoint size) {
    flush();
    viewportSize = FloatPoint(size.x, size.y);
    m_backend->resize(size);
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
    prepareDraw(texture, currentTexture, *batchGeometry, *m_backend, batchGeometry->isFull());
    batchGeometry->addQuad(textureRect, position, size, origin, angleRad, color);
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
    prepareDraw(atlasTexture, currentTexture, *batchGeometry, *m_backend, batchGeometry->isFull());
    batchGeometry->addIrregularQuad(whiteRect, p0, p1, p2, p3, color);
}

Image Renderer::takeScreenshot() const {
    return m_backend->readPixels();
}

TextureHandle Renderer::createTexture(const Image& image, ScaleMode scaleMode,
    WrapMode wrapMode, float maxAnisotropy) {
    return m_backend->createTexture(image, scaleMode, scaleMode, wrapMode, maxAnisotropy);
}

TextureHandle Renderer::createTexture(const Image& image, ScaleMode minFilter, ScaleMode magFilter,
    WrapMode wrapMode, float maxAnisotropy) {
    return m_backend->createTexture(image, minFilter, magFilter, wrapMode, maxAnisotropy);
}
