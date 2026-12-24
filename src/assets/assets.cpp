#include "assets.hpp"
//
#include "engine/io/io.hpp"
#include "engine/render/load_png.hpp"
#include "engine/io/folders.hpp"
#include "engine/render/text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/render/shader.hpp"

static void loadTextures(Atlas& atlas, Texture2D& mainTexture, Renderer& renderer) {
    atlas.clear();
    for (const auto& entry : io::getFilesRecursive("res/images")) {
        atlas.addTexture(String(entry.path().stem().string().c_str()), png::load(entry)); 
    }
    atlas.addTexture(String("vc_latin"),   png::load("res/fonts/vc_latin.png"));
    atlas.addTexture(String("vc_cyrilic"), png::load("res/fonts/vc_cyrilic.png"));

    Image whiteRect(1, 1);
    whiteRect.setPixel(0, 0, 0xFF'FF'FF'FF);
    atlas.addTexture(String("white_rect"), whiteRect);

    mainTexture = Texture2D(atlas.build());
    renderer.setMainTexture(mainTexture);
    renderer.setWhiteRect(atlas.at(String("white_rect")));
    text::setFont(atlas.at(String("vc_latin")), atlas.at(String("vc_cyrilic")), atlas.getSize());
}

static void loadSounds(Audio& audio) {
    for (const auto& entry : io::getFilesRecursive("res/sounds")) {
        audio.loadSound(entry.path());
    }
}

void Assets::load(Renderer& renderer) {
    loadTextures(atlas, mainTexture, renderer);
    loadSounds(audio);

    std::filesystem::path path = "res/shaders";
    VShader main(path / "main.vert");
    using SPr = ShaderProgram;
    using namespace blend;
    shaders.base = SPr(main, FShader(path / "texturing.frag"), Pipeline());
    shaders.lighting = SPr(VShader(path / "lighting.vert"), FShader(path / "lighting.frag"), Pipeline(ONE, ONE, true));
    shaders.star = SPr(VShader(path / "star.vert"), FShader(path / "star.frag"), Pipeline());
    shaders.ui = SPr(main, FShader(path / "ui.frag"), Pipeline());
    shaders.uiOneChannel = SPr(main, FShader(path / "ui_one_channel.frag"), Pipeline());
}
