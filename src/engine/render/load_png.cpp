#include "load_png.hpp"
//
#include <cstdint>
#include <cstring>
#include <memory>
#include <spng/spng.h>
#include "engine/debug/logger.hpp"
#include "engine/io/io.hpp"

static debug::Logger logger("png_load");

struct SpngContextDeleter {
    void operator()(spng_ctx* ctx) const noexcept {
        if (ctx) spng_ctx_free(ctx);
    }
};
using SpngContextPtr = std::unique_ptr<spng_ctx, SpngContextDeleter>;

Image png::load(const std::filesystem::path& path) {
    const std::vector<uint8_t> blob = io::readBinFile(path, io::Log::only_error);
    if (blob.empty()) {
        return Image();
    }

    SpngContextPtr ctx(spng_ctx_new(0));
    if (!ctx) {
        logger.error("Failed to create spng context for '{}'.", path.string());
        return Image();
    }

    int err = spng_set_png_buffer(ctx.get(), blob.data(), blob.size());
    if (err != 0) {
        logger.error("spng_set_png_buffer failed for '{}': {}", path.string(), spng_strerror(err));
        return Image();
    }

    spng_ihdr ihdr{};
    err = spng_get_ihdr(ctx.get(), &ihdr);
    if (err != 0) {
        logger.error("spng_get_ihdr failed for '{}': {}", path.string(), spng_strerror(err));
        return Image();
    }

    size_t out_size = 0;
    err = spng_decoded_image_size(ctx.get(), SPNG_FMT_RGBA8, &out_size);
    if (err != 0) {
        logger.error("spng_decoded_image_size failed for '{}': {}", path.string(), spng_strerror(err));
        return Image();
    }

    Image result(int(ihdr.width), int(ihdr.height), 4);
    if (result.data.size() != out_size) {
        logger.error("Buffer size mismatch for '{}'.", path.string());
        return Image();
    }

    err = spng_decode_image(ctx.get(), result.data.data(), out_size, SPNG_FMT_RGBA8, SPNG_DECODE_TRNS);
    if (err != 0) {
        logger.error("spng_decode_image failed for '{}': {}", path.string(), spng_strerror(err));
        return Image();
    }

    return result;
}

bool png::save(const std::filesystem::path& path, const Image& image) {
    if (!image.valid()) {
        logger.error("Cannot save invalid image: '{}'", path.string());
        return false;
    }

    uint8_t colorType = 0;
    switch (image.channels) {
    case 1: colorType = SPNG_COLOR_TYPE_GRAYSCALE; break;
    case 2: colorType = SPNG_COLOR_TYPE_GRAYSCALE_ALPHA; break;
    case 3: colorType = SPNG_COLOR_TYPE_TRUECOLOR; break;
    case 4: colorType = SPNG_COLOR_TYPE_TRUECOLOR_ALPHA; break;
    default:
        logger.error("Unsupported channel count ({}) for '{}'", image.channels, path.string());
        return false;
    }

    SpngContextPtr ctx(spng_ctx_new(SPNG_CTX_ENCODER));
    if (!ctx) {
        logger.error("Failed to create spng encoder context for '{}'", path.string());
        return false;
    }

    int err = spng_set_option(ctx.get(), SPNG_ENCODE_TO_BUFFER, 1);
    if (err != 0) {
        logger.error("spng_set_option failed for '{}': {}", path.string(), spng_strerror(err));
        return false;
    }

    spng_ihdr ihdr{};
    ihdr.width = uint32_t(image.width);
    ihdr.height = uint32_t(image.height);
    ihdr.bit_depth = 8;
    ihdr.color_type = colorType;

    err = spng_set_ihdr(ctx.get(), &ihdr);
    if (err != 0) {
        logger.error("spng_set_ihdr failed for '{}': {}", path.string(), spng_strerror(err));
        return false;
    }

    err = spng_encode_image(ctx.get(), image.data.data(), image.data.size(), SPNG_FMT_PNG, SPNG_ENCODE_FINALIZE);
    if (err != 0) {
        logger.error("spng_encode_image failed for '{}': {}", path.string(), spng_strerror(err));
        return false;
    }

    size_t pngSize = 0;
    uint8_t* pngBuf = reinterpret_cast<uint8_t*>(spng_get_png_buffer(ctx.get(), &pngSize, &err));
    if (!pngBuf || err != 0) {
        logger.error("spng_get_png_buffer failed for '{}': {}", path.string(), spng_strerror(err));
        return false;
    }

    return io::writeBinFile(path, std::span<const uint8_t>(pngBuf, pngSize));
}
