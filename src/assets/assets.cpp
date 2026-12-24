#include "assets.hpp"
//
#include "engine/io/io.hpp"
#include "engine/render/load_png.hpp"
#include "engine/io/folders.hpp"
#include "engine/render/text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/shader.hpp"

static void loadTextures(Atlas& atlas, Renderer& renderer) {
    atlas.clear();
    for (const auto& entry : io::getFilesRecursive("res/images")) {
        atlas.addTexture(String(entry.path().stem().string().c_str()), png::load(entry)); 
    }
    atlas.addTexture(String("vc_latin"),   png::load("res/fonts/vc_latin.png"));
    atlas.addTexture(String("vc_cyrilic"), png::load("res/fonts/vc_cyrilic.png"));

    Image whiteRect(1, 1);
    whiteRect.setPixel(0, 0, 0xFF'FF'FF'FF);
    atlas.addTexture(String("white_rect"), whiteRect);

    renderer.createAtlasTexture(atlas.build());
    renderer.setWhiteRect(atlas.at(String("white_rect")));
    text::setFont(atlas.at(String("vc_latin")), atlas.at(String("vc_cyrilic")), atlas.getSize());
}

static void loadSounds(Audio& audio) {
    for (const auto& entry : io::getFilesRecursive("res/sounds")) {
        audio.loadSound(entry.path());
    }
}

void Assets::load(Renderer& renderer) {
    loadTextures(atlas, renderer);
    loadSounds(audio);

    std::filesystem::path path = "res/shaders";
    VShader vertex(path / "vertex.glsl");
    using Vs = VShader;
    using Fs = FShader;
    using Sp = ShaderProgram;
    using namespace blend;
    shaders.base = Sp(vertex, Fs(path / "fragment_texturing.glsl"), Pipeline());
    shaders.lighting = Sp(Vs(path / "vertex_lighting.glsl"), Fs(path / "fragment_lighting.glsl"), Pipeline(ONE, ONE, true));
    shaders.star = Sp(Vs(path / "vertex_star.glsl"), Fs(path / "fragment_star.glsl"), Pipeline());
    shaders.ui = Sp(vertex, Fs(path / "fragment_ui.glsl"), Pipeline());
    shaders.uiOneChannel = Sp(vertex, Fs(path / "fragment_ui_one_channel.glsl"), Pipeline());
}
