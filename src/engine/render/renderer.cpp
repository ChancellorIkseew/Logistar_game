#include "renderer.hpp"
//
#include "engine/debug/logger.hpp"
#include "image.hpp"
#include "render_backend.hpp"
#include "render_geometry.hpp"
#include "shader_program.hpp"

static debug::Logger logger("renderer");

RenderBackend* Renderer::currentBackend = nullptr;
RenderBackend& Renderer::getBackend() { return *currentBackend; }

Renderer::Renderer(std::unique_ptr<RenderBackend> backend, const IntPoint size) :
    viewportSize(FloatPoint(size.x, size.y)), m_backend(std::move(backend)) {
    currentBackend = m_backend.get();
    batchGeometry = std::make_unique<RenderGeometry>();
    logger.info("Renderer created, backend: {}", m_backend->getName());
}

Renderer::~Renderer() {
    atlasTexture.reset();
    currentBackend = nullptr;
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

void Renderer::setShaderProgram(const ShaderProgram& shaderProgram) {
    const Pipeline pipeline = shaderProgram.getPipeline();

    if (pipeline.useLightmap != targetLightmap) {
        flush();
        targetLightmap = pipeline.useLightmap;
        m_backend->setRenderTarget(targetLightmap ? RenderTarget::lightmap : RenderTarget::screen);
        currentTexture = 0;
    }

    if (shaderProgram.getHandle() != currentShaderProgram) {
        flush();
        currentShaderProgram = shaderProgram.getHandle();
    }
    m_backend->setProgram(currentShaderProgram, pipeline);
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

static inline void prepareDraw(const Texture2D& texture2D, uintptr_t& currentTexture,
    RenderGeometry& batchGeometry, RenderBackend& backend, const bool full) {
    if (texture2D.getHandle() != currentTexture || full) {
        if (!batchGeometry.empty()) {
            backend.drawSprites(batchGeometry.data(), batchGeometry.spriteCount());
            batchGeometry.clear();
        }
        currentTexture = texture2D.getHandle();
        backend.setTexture(currentTexture);
    }
}

void Renderer::draw(const Texture2D& texture2D, const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color) {
    prepareDraw(texture2D, currentTexture, *batchGeometry, *m_backend, batchGeometry->isFull());
    batchGeometry->addQuad(textureRect, position, size, origin, angleRad, color);
}

void Renderer::draw(const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color) {
    draw(*atlasTexture, textureRect, position, size, origin, angleRad, color);
}

void Renderer::drawRect(const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color) {
    draw(*atlasTexture, whiteRect, position, size, origin, angleRad, color);
}

void Renderer::drawIrregularQuad(const FloatPoint p0, const FloatPoint p1,
    const FloatPoint p2, const FloatPoint p3, const uint32_t color) {
    prepareDraw(*atlasTexture, currentTexture, *batchGeometry, *m_backend, batchGeometry->isFull());
    batchGeometry->addIrregularQuad(whiteRect, p0, p1, p2, p3, color);
}

void Renderer::createAtlasTexture(const Image& image) {
    if (image.valid())
        atlasTexture.emplace(image);
}

Image Renderer::takeScreenshot() const {
    return m_backend->readPixels();
}
