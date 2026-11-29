#include "assets.hpp"
//
#include "engine/io/folders.hpp"
#include "engine/render/glad/glad.h"
#include "engine/render/text.hpp"

static void loadTextures(Atlas& atlas, Renderer& renderer) {
    atlas.clear();
    for (const auto& entry : fs::recursive_directory_iterator(io::folders::SOUNDS)) {
        atlas.addTexture(entry.path());
    }

    atlas.addTexture(io::folders::FONTS / "vc_latin.png");
    atlas.addTexture(io::folders::FONTS / "vc_cyrilic.png");
    atlas.build(renderer);
    text::setFont(atlas.at(String("vc_latin")), atlas.at(String("vc_cyrilic")), atlas.getSize());
}

static void loadSounds(Audio& audio) {
    for (const auto& entry : fs::recursive_directory_iterator(io::folders::SOUNDS)) {
        audio.loadSound(entry.path());
    }
}

void Assets::load(Renderer& renderer) {
    loadTextures(atlas, renderer);
    loadSounds(audio);

    auto path = io::folders::RES / "shaders";
    shaders.baseShader.emplace(path / "vertex.glsl", path / "fragment_texturing.glsl", Pipeline());
    shaders.lightingShader.emplace(path / "vertex_lighting.glsl", path / "fragment_lighting.glsl", Pipeline(GL_ONE, GL_ONE, true));
    shaders.starShader.emplace(path / "vertex_star.glsl", path / "fragment_star.glsl", Pipeline());
    shaders.uiShader.emplace(path / "vertex.glsl", path / "fragment_ui.glsl", Pipeline());
}
