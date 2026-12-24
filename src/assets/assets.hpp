#pragma once
#include "engine/render/atlas.hpp"
#include "engine/render/texture_2d.hpp"
#include "engine/audio/audio.hpp"
#include "shaders.hpp"

class Renderer;

class Assets {
    Texture2D mainTexture;
    Shaders shaders;
    Atlas atlas;
    Audio audio;
public:
    Assets() = default;
    void load(Renderer& renderer);
    //
    const Texture2D& getMainTexture() const noexcept { return mainTexture; }
    const Shaders& getShaders() const noexcept { return shaders; }
    const Atlas&   getAtlas()   const noexcept { return atlas; }
    const Audio&   getAudio()   const noexcept { return audio; }
    //
    Audio& getAudio() noexcept { return audio; }
};
