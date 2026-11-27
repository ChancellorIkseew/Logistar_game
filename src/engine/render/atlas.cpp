#include "atlas.hpp"
//
#include <SDL3/SDL_render.h>
#include <unordered_map>
#include "engine/debug/logger.hpp"
#include "engine/io/io.hpp"
#include "packer/packer.hpp"
#include "renderer.hpp"
#include "load_png.hpp"
#include "surface.hpp"

static void blitImage(const PNGImage& src, PNGImage& dst, const PixelCoord position) {
    const int channels = src.channels;
    const size_t srcLine = size_t(src.width) * channels;
    const size_t dstLine = size_t(dst.width) * channels;

    uint8_t* dstStart = dst.data.data() + (size_t(position.y) * dst.width + size_t(position.x)) * channels;
    const uint8_t* srcStart = src.data.data();

    for (int i = 0; i < src.height; ++i) {
        std::memcpy(dstStart + i * dstLine, srcStart + i * srcLine, srcLine);
    }
}

namespace fs = std::filesystem;
constexpr Uint32 TRANSPARENT = 0U;
static debug::Logger logger("texture_atlas");

void Atlas::addTexture(const fs::path& path) {
    std::string name = path.filename().stem().string();
    if (atlas.contains(name)) {
        logger.warning("Texture already exists: \"{}\".", name);
        return;
    }
    std::string blob = io::readFile(path, io::Log::only_error);
    PNGImage image = loadPNG(blob);

    //SDL_IOStream* stream = SDL_IOFromConstMem(blob.data(), blob.size());
    //Surface surface(SDL_LoadPNG_IO(stream, true));
    //if (!surface.raw()) {
        //logger.error("Texture was not created. File: {} Error: {}", path.string(), SDL_GetError());
        //return;
    //}



    atlas.emplace(name, TextureRect(0.f, 0.f, float(image.width), float(image.height)));
    temporarySurfaces.emplace(name, std::move(image));
}

void Atlas::build(Renderer& renderer) {
    if (atlas.empty()) {
        logger.error("Atlas::build — атлас пуст, size=0");
        return;
    }

    size = packer::arrangeRects(atlas);

    PNGImage common;
    common.width = size.x;
    common.height = size.y;
    common.channels = 4;
    common.data.assign(common.width * common.height * common.channels, 0);


    /*
    Surface commonSurface(SDL_CreateSurface(
        int(size.x), int(size.y), SDL_PIXELFORMAT_RGBA32
    ));
    if (!commonSurface.raw()) {
        logger.error("SDL_CreateSurface failed: {}", SDL_GetError());
        return;
    }
    SDL_FillSurfaceRect(commonSurface.raw(), nullptr, TRANSPARENT);
    */
    for (auto& [name, rect] : atlas) {
        const SDL_Rect sdlRect{
            .x = int(rect.x), .y = int(rect.y),
            .w = int(rect.w), .h = int(rect.h),
        };
        auto& srcImage = temporarySurfaces.at(name);
        /*
        // 1. Число каналов должно совпадать с форматом!
        //    Либо требуйте RGBA в loadPNG, либо выбирайте формат по channels.
        SDL_PixelFormat fmt;
        int pitch;
        switch (srcImage.channels) {
        case 3:
            fmt = SDL_PIXELFORMAT_RGB24;
            pitch = srcImage.width * 3;
            break;
        case 4:
            fmt = SDL_PIXELFORMAT_RGBA32;
            pitch = srcImage.width * 4;
            break;
        default:
            logger.error("Texture \"{}\" has unsupported channels={}",
                name, srcImage.channels);
            continue;
        }

        Surface src(SDL_CreateSurfaceFrom(
            srcImage.width, srcImage.height, fmt,
            srcImage.data.data(), pitch
        ));
        if (!src.raw()) {
            logger.error("SDL_CreateSurfaceFrom failed for \"{}\": {}",
                name, SDL_GetError());
            continue;
        }

        SDL_BlitSurface(src.raw(), nullptr, commonSurface.raw(), &sdlRect);
        */

        if (common.channels == srcImage.channels) {
            logger.attention("trying create {}", name);
            blitImage(srcImage, common, PixelCoord(rect.x, rect.y));
        }



        // Нормализуем в UV [0..1]
        rect.x /= size.x;
        rect.y /= size.y;
        rect.w /= size.x;
        rect.h /= size.y;
    }

    renderer.createAtlasTexture(common);
    temporarySurfaces.clear();
    renderer.setWhiteRect(Atlas::at("white_rect"));
}

TextureRect Atlas::at(const std::string& name) const noexcept {
    if (atlas.contains(name))
        return atlas.at(name);
    logger.error("Texture was not created yet or does not exist: \"{}\".", name);
    return NULL_TEXTURE_RECT;
}

void Atlas::clear() {
    atlas.clear();
    temporarySurfaces.clear();
}
