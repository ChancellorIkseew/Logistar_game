#include "assets.hpp"
//
#include "engine/io/io.hpp"
#include "engine/render/load_png.hpp"
#include "engine/io/folders.hpp"
#include "engine/render/text.hpp"
#include "engine/render/renderer.hpp"

static void loadTextures(Atlas& atlas, Renderer& renderer) {
    atlas.clear();
    for (const auto& entry : fs::recursive_directory_iterator(io::folders::IMAGES)) {
        if (entry.is_regular_file())
            atlas.addTexture(String(entry.path().stem().string().c_str()), png::load(entry)); 
    }
    atlas.addTexture(String("vc_latin"),   png::load(io::folders::FONTS / "vc_latin.png"));
    atlas.addTexture(String("vc_cyrilic"), png::load(io::folders::FONTS / "vc_cyrilic.png"));

    Image whiteRect(1, 1);
    whiteRect.setPixel(0, 0, 0xFF'FF'FF'FF);
    atlas.addTexture(String("white_rect"), whiteRect);

    renderer.createAtlasTexture(atlas.build());
    renderer.setWhiteRect(atlas.at(String("white_rect")));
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
    // Pipeline: source blend, destination blend, renders into lightmap, fragment samplers count.
    constexpr BlendFactor SRC = BlendFactor::src_alpha, DST = BlendFactor::one_minus_src_alpha;
    shaders.base.emplace(path / "vertex.glsl", path / "fragment_texturing.glsl", Pipeline(SRC, DST, false, 2));
    shaders.lighting.emplace(path / "vertex_lighting.glsl", path / "fragment_lighting.glsl",
        Pipeline(BlendFactor::one, BlendFactor::one, true, 0));
    shaders.star.emplace(path / "vertex_star.glsl", path / "fragment_star.glsl", Pipeline(SRC, DST, false, 0));
    shaders.ui.emplace(path / "vertex.glsl", path / "fragment_ui.glsl", Pipeline(SRC, DST, false, 1));
    shaders.uiOneChannel.emplace(path / "vertex.glsl", path / "fragment_ui_one_channel.glsl", Pipeline(SRC, DST, false, 1));
}
