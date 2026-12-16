#include "renderer.hpp"
//
#include <stdexcept>
#include <glad/glad.h>
#include "engine/debug/logger.hpp"
#include "framebuffer.hpp"
#include "image.hpp"
#include "render_geometry.hpp"
#include "shader_program.hpp"

static debug::Logger logger("renderer");

Renderer::Renderer(const IntPoint size) : viewportSize(FloatPoint(size.x, size.y)) {
    if (!gladLoadGL())
        throw std::runtime_error("GLAD initialization failed");

    batchGeometry = std::make_unique<RenderGeometry>();
    lightmapFBO = std::make_unique<LightmapFramebuffer>(size);

    glCreateBuffers(1, &uboView);
    glNamedBufferData(uboView, sizeof(float[16]), nullptr, GL_DYNAMIC_DRAW);
    constexpr unsigned int SLOT = 0;
    glBindBufferBase(GL_UNIFORM_BUFFER, SLOT, uboView);
    logger.info("GLAD initialized, renderer created");
}

Renderer::~Renderer() {
    if (uboView != 0)
        glDeleteBuffers(1, &uboView);
}

void Renderer::setScissor(const IntPoint pos, const IntPoint size) {
    batchGeometry->flush();
    if (!scissorEnabled) {
        glEnable(GL_SCISSOR_TEST);
        scissorEnabled = true;
    }
    const int glPosY = static_cast<int>(viewportSize.y) - (pos.y + size.y);
    glScissor(pos.x, glPosY, size.x, size.y);
}

void Renderer::resetScissor() {
    batchGeometry->flush();
    glDisable(GL_SCISSOR_TEST);
    scissorEnabled = false;
}

void Renderer::setShaderProgram(const ShaderProgram& shaderProgram) {
    const Pipeline pipeline = shaderProgram.getPipeline();

    if (pipeline.useLightmap != targetLightmap) {
        batchGeometry->flush();
        targetLightmap = pipeline.useLightmap;
        if (targetLightmap) {
            lightmapFBO->bindForRender();
            glClear(GL_COLOR_BUFFER_BIT);
        }
        else {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glBindTextureUnit(1, lightmapFBO->getTextureID());
        }
        currentTextureID.value = 0;
    }

    if (shaderProgram.getID() != currentShaderProgramID) {
        batchGeometry->flush();
        currentShaderProgramID = shaderProgram.getID();
        glUseProgram(currentShaderProgramID);
    }

    glEnable(GL_BLEND);
    glBlendFunc(pipeline.srcBlend, pipeline.dstBlend);
}

void Renderer::setView(const float scale, const FloatPoint translation) {
    batchGeometry->flush();
    GLfloat view[16] = {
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

    glNamedBufferSubData(uboView, 0, sizeof(view), view);
}

void Renderer::clear() {
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

void Renderer::present() {
    batchGeometry->flush();
}

void Renderer::resize(const IntPoint size) {
    viewportSize = FloatPoint(size.x, size.y);
    glViewport(0, 0, size.x, size.y);
    if (lightmapFBO)
        lightmapFBO->resize(size);
}

static inline void prepareDraw(const Texture2D& texture2D, TextureHandle& currentTextureID, RenderGeometry& batchGeometry) {
    if (texture2D.getID() != currentTextureID || batchGeometry.isFull()) {
        batchGeometry.flush();
        currentTextureID = texture2D.getID();
        constexpr unsigned int SLOT = 0;
        glBindTextureUnit(SLOT, GLuint(currentTextureID.value));
    }
}

void Renderer::draw(const Texture2D& texture2D, const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color)
{
    prepareDraw(texture2D, currentTextureID, *batchGeometry);
    batchGeometry->addQuad(textureRect, position, size, origin, angleRad, color);
}

void Renderer::draw(const TextureRect& textureRect,
    const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color)
{
    draw(*atlasTexture, textureRect, position, size, origin, angleRad, color);
}

void Renderer::drawRect(const FloatPoint position, const FloatPoint size,
    const FloatPoint origin, const float angleRad, const uint32_t color)
{
    draw(*atlasTexture, whiteRect, position, size, origin, angleRad, color);
}

void Renderer::drawIrregularQuad(const FloatPoint p0, const FloatPoint p1,
    const FloatPoint p2, const FloatPoint p3, const uint32_t color) {
    prepareDraw(*atlasTexture, currentTextureID, *batchGeometry);
    batchGeometry->addIrregularQuad(whiteRect, p0, p1, p2, p3, color);
}

void Renderer::createAtlasTexture(const Image& image) {
    if (image.valid())
        atlasTexture.emplace(image);
}

Image Renderer::takeScreenshot() const {
    const int width = static_cast<int>(viewportSize.x);
    const int height = static_cast<int>(viewportSize.y);
    constexpr int CHANNELS = 4;
    std::vector<uint8_t> imageData(width * height * CHANNELS);

    constexpr int SCREEN_BUFFER = 0;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, SCREEN_BUFFER);
    GLint oldAlignment;
    glGetIntegerv(GL_PACK_ALIGNMENT, &oldAlignment);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, imageData.data());
    glPixelStorei(GL_PACK_ALIGNMENT, oldAlignment);
    //
    const size_t rowBytes = size_t(width) * CHANNELS;
    uint8_t* pixels = imageData.data();
    //
    for (int i = 0; i < height / 2; ++i) {
        uint8_t* topRow = pixels + size_t(i) * rowBytes;
        uint8_t* bottomRow = pixels + size_t(height - 1 - i) * rowBytes;
        std::swap_ranges(topRow, topRow + rowBytes, bottomRow);
    }
    return Image(width, height, CHANNELS, std::move(imageData));
}
