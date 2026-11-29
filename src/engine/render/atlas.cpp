#include "atlas.hpp"
//
#include "engine/debug/logger.hpp"
#include "engine/io/io.hpp"
#include "packer/packer.hpp"
#include "renderer.hpp"
#include "load_png.hpp"

namespace fs = std::filesystem;
static debug::Logger logger("texture_atlas");

static void blitImage(const Image& src, Image& dst, const PixelCoord position) {
    const int channels = src.channels;
    const size_t srcLine = size_t(src.width) * channels;
    const size_t dstLine = size_t(dst.width) * channels;

    uint8_t* dstStart = dst.data.data() + (size_t(position.y) * dst.width + size_t(position.x)) * channels;
    const uint8_t* srcStart = src.data.data();

    for (int i = 0; i < src.height; ++i) {
        std::memcpy(dstStart + i * dstLine, srcStart + i * srcLine, srcLine);
    }
}

void Atlas::addTexture(const fs::path& path) {
    String name = String(path.filename().stem().string().c_str());
    if (atlas.contains(name))
        return logger.warning("Image already exists: '{}'.", name.c_str());
    std::string blob = io::readFile(path, io::Log::only_error);
    Image image = loadPNG(blob);
    if (!image.valid())
        return logger.error("Failed to load image: '{}'.", name);
    atlas.emplace(name, TextureRect(0.f, 0.f, float(image.width), float(image.height)));
    temporarySurfaces.emplace(name, std::move(image));
}

void Atlas::build(Renderer& renderer) {
    Image whiteRect(1, 1);
    whiteRect.setPixel(0, 0, 0xFF'FF'FF'FF);
    atlas.emplace("white_rect", TextureRect(0.f, 0.f, float(whiteRect.width), float(whiteRect.height)));
    temporarySurfaces.emplace("white_rect", std::move(whiteRect));

    size = packer::arrangeRects(atlas);
    Image common(size.x, size.y);

    for (auto& [name, rect] : atlas) {
        auto& srcImage = temporarySurfaces.at(name);
        if (common.channels == srcImage.channels) {
            blitImage(srcImage, common, PixelCoord(rect.x, rect.y));
        }

        rect.x /= size.x;
        rect.y /= size.y;
        rect.w /= size.x;
        rect.h /= size.y;
    }

    renderer.createAtlasTexture(common);
    temporarySurfaces.clear();
    renderer.setWhiteRect(Atlas::at(String("white_rect")));
}

TextureRect Atlas::at(const String& name) const noexcept {
    if (atlas.contains(name))
        return atlas.at(name);
    logger.error("Texture was not created yet or does not exist: '{}'.", name.c_str());
    return NULL_TEXTURE_RECT;
}

void Atlas::clear() {
    atlas.clear();
    temporarySurfaces.clear();
}
