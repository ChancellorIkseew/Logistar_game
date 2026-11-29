#pragma once
#include <stdexcept>
#include "config.hpp"
#include "engine/coords/int_point.hpp"
#include "glad/glad.h"

class LightmapFramebuffer {
    unsigned int fbo = 0;
    unsigned int textureID = 0;
    IntPoint currentSize;
public:
    LightmapFramebuffer(const IntPoint size) {
        init(size);
    }

    ~LightmapFramebuffer() {
        cleanup();
    }

    void init(const IntPoint size) {
        currentSize = size;

        constexpr GLsizei FRAMEBUFFERS_COUNT = 1;
        glCreateFramebuffers(FRAMEBUFFERS_COUNT, &fbo);
        //
        constexpr GLsizei TEXTURES_COUNT = 1;
        glCreateTextures(GL_TEXTURE_2D, TEXTURES_COUNT, &textureID);
        // 
        constexpr GLsizei MIPMAP_LEVELS_COUNT = 1;
        glTextureStorage2D(textureID, MIPMAP_LEVELS_COUNT, GL_RGB8, size.x, size.y);
        //
        glTextureParameteri(textureID, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTextureParameteri(textureID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTextureParameteri(textureID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(textureID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        //
        constexpr GLint MIPMAP_LEVEL = 0;
        glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, textureID, MIPMAP_LEVEL);

        if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            throw std::runtime_error("Framebuffer is not complete!");
        }
    }

    void resize(const IntPoint size) {
        if (size != currentSize)
            return;
        cleanup();
        init(size);
    }

    void bindForRender() const noexcept {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    }

    unsigned int getTextureID() const noexcept {
        return textureID;
    }

private:
    void cleanup() {
        if (fbo) glDeleteFramebuffers(1, &fbo);
        if (textureID) glDeleteTextures(1, &textureID);
        fbo = 0;
        textureID = 0;
    }

    t1_disable_copy_and_move(LightmapFramebuffer)
};
