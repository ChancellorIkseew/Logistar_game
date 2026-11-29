#include "load_png.hpp"
//
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include <ZLIB/zlib.h>
#include "engine/debug/logger.hpp"
#include "engine/io/io.hpp"

static debug::Logger logger("png_load");

// ---------- big-endian чтение ----------
static constexpr uint32_t readU32BigEndian(const uint8_t* p) {
    return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) |
        (uint32_t(p[2]) << 8) | uint32_t(p[3]);
}

// ---------- предиктор Пэта ----------
static int paeth(int a, int b, int c) {
    int p = a + b - c;
    int pa = std::abs(p - a);
    int pb = std::abs(p - b);
    int pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc)             return b;
    return c;
}

// ---------- главная функция ----------
Image png::load(const std::filesystem::path& path) {
    const std::string blob = io::readFile(path, io::Log::only_error);

    // 1. Проверка сигнатуры PNG
    constexpr uint8_t SIGNATURE[8] = { 0x89, 'P','N','G', 0x0D, 0x0A, 0x1A, 0x0A };
    if (blob.size() < 8 || std::memcmp(blob.data(), SIGNATURE, 8) != 0) {
        logger.error("File is not PNG: '{}'.", path.string());
        return Image();
    } 

    // 2. Проход по чанкам
    int width = 0, height = 0, bit_depth = 0, color_type = 0;
    std::vector<uint8_t> idat;     // сюда склеиваем все IDAT

    size_t pos = 8;
    while (pos + 12 <= blob.size()) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(blob.data()) + pos;
        uint32_t len = readU32BigEndian(p);
        char type[5] = {};
        std::memcpy(type, p + 4, 4);
        const uint8_t* data = p + 8;
        pos += 12 + len;            // 8 (header) + len + 4 (CRC)

        if (std::strcmp(type, "IHDR") == 0) {
            width = int(readU32BigEndian(data));
            height = int(readU32BigEndian(data + 4));
            bit_depth = data[8];
            color_type = data[9];
            if (bit_depth != 8) {
                logger.error("Supports only 8-bit: '{}'.", path.string());
                return Image();
            }
            if (data[12] != 0) {
                logger.error("Interlace not supported: '{}'.", path.string());
                return Image();
            }
        }
        else if (std::strcmp(type, "IDAT") == 0) {
            idat.insert(idat.end(), data, data + len);
        }
        else if (std::strcmp(type, "IEND") == 0) {
            break;
        }
        // PLTE, tEXt, gAMA, ... — пропускаем
    }

    // 3. Число каналов по color type
    int channels;
    switch (color_type) {
    case 0: channels = 1; break; // grayscale
    case 2: channels = 3; break; // RGB
    case 4: channels = 2; break; // grayscale + alpha
    case 6: channels = 4; break; // RGBA
    default:
        logger.error("Color type not supported (palette missed): '{}'.", path.string());
        return Image();
    }

    // 4. zlib-декомпрессия/*
    const size_t stride = size_t(width) * channels;
    const size_t raw_size = (stride + 1) * height;   // +1 байт на фильтр в каждой строке
    std::vector<uint8_t> raw(raw_size);
    uLong out_len = uLong(raw_size);
    if (uncompress(raw.data(), &out_len, idat.data(), uLong(idat.size())) != Z_OK) {
        logger.error("Zlib decompression error: '{}'.", path.string());
        return Image();
    }
        
    raw.resize(out_len);


    // 5. Обратная фильтрация — восстанавливаем пиксели
    std::vector<uint8_t> pixels(stride * height);
    for (int y = 0; y < height; y++) {
        const uint8_t* line = raw.data() + size_t(y) * (stride + 1);
        uint8_t        filter = line[0];
        const uint8_t* src = line + 1;
        uint8_t* dst = pixels.data() + size_t(y) * stride;
        const uint8_t* prev = (y > 0)
            ? pixels.data() + size_t(y - 1) * stride
            : nullptr;

        for (size_t i = 0; i < stride; i++) {
            int a = (i >= size_t(channels)) ? dst[i - channels] : 0;            // слева
            int b = prev ? prev[i] : 0;                                          // сверху
            int c = (prev && i >= size_t(channels)) ? prev[i - channels] : 0;    // сверху-слева
            int x = src[i];
            int v;
            switch (filter) {
            case 0: v = x;                  break;   // None
            case 1: v = x + a;              break;   // Sub
            case 2: v = x + b;              break;   // Up
            case 3: v = x + (a + b) / 2;    break;   // Average
            case 4: v = x + paeth(a, b, c); break;   // Paeth
            default:
                //throw std::runtime_error("неизвестный тип фильтра");
                return Image();
            }
            dst[i] = uint8_t(v & 0xFF);   // mod 256
        }
    }

    // 6. Конвертация в RGBA, если channels < 4
    if (channels != 4) {
        std::vector<uint8_t> rgba(size_t(width) * size_t(height) * 4);
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                const size_t srcIdx = (size_t(y) * width + x) * channels;
                const size_t dstIdx = (size_t(y) * width + x) * 4;
                uint8_t r, g, b, a;
                switch (channels) {
                case 1:  // grayscale
                    r = g = b = pixels[srcIdx];
                    a = 255;
                    break;
                case 2:  // grayscale + alpha
                    r = g = b = pixels[srcIdx];
                    a = pixels[srcIdx + 1];
                    break;
                case 3:  // RGB
                    r = pixels[srcIdx];
                    g = pixels[srcIdx + 1];
                    b = pixels[srcIdx + 2];
                    a = 255;
                    break;
                default: // 4 — не должно случаться, но на всякий
                    r = pixels[srcIdx];
                    g = pixels[srcIdx + 1];
                    b = pixels[srcIdx + 2];
                    a = pixels[srcIdx + 3];
                    break;
                }
                rgba[dstIdx] = r;
                rgba[dstIdx + 1] = g;
                rgba[dstIdx + 2] = b;
                rgba[dstIdx + 3] = a;
            }
        }
        pixels = std::move(rgba);
        channels = 4;
    }

    return Image(width, height, channels, std::move(pixels));
}


static void writeU32BigEndian(uint8_t* p, uint32_t v) {
    p[0] = uint8_t((v >> 24) & 0xFF);
    p[1] = uint8_t((v >> 16) & 0xFF);
    p[2] = uint8_t((v >> 8) & 0xFF);
    p[3] = uint8_t(v & 0xFF);
}

static void appendU32BigEndian(std::vector<uint8_t>& out, uint32_t v) {
    out.push_back(uint8_t((v >> 24) & 0xFF));
    out.push_back(uint8_t((v >> 16) & 0xFF));
    out.push_back(uint8_t((v >> 8) & 0xFF));
    out.push_back(uint8_t(v & 0xFF));
}

// ---------- запись PNG-чанка ----------
// length(4) | type(4) | data(len) | CRC(4)
static void writeChunk(std::vector<uint8_t>& out, const char* type, const uint8_t* data, size_t len) {
    appendU32BigEndian(out, uint32_t(len));
    for (int i = 0; i < 4; i++) out.push_back(uint8_t(type[i]));
    if (len > 0 && data != nullptr)
        out.insert(out.end(), data, data + len);

    // CRC32 считается по type + data (по стандарту PNG)
    uLong crc = crc32(0L, Z_NULL, 0);
    crc = crc32(crc, reinterpret_cast<const Bytef*>(type), 4);
    if (len > 0 && data != nullptr)
        crc = crc32(crc, reinterpret_cast<const Bytef*>(data), uLong(len));
    appendU32BigEndian(out, uint32_t(crc));
}

bool png::save(const std::filesystem::path& path, const Image& image) {
    if (!image.valid()) {
        logger.error("Cannot save invalid image: '{}'.", path.string());
        return false;
    }
    if (image.channels != 4) {
        logger.error("Only RGBA supported for saving (got channels={}): '{}'.",
            image.channels, path.string());
        return false;
    }

    // 1. Применяем фильтр None (0) к каждой строке
    //    PNG-поток: [filter_byte][pixels_row] [filter_byte][pixels_row] ...
    const size_t stride = size_t(image.width) * size_t(image.channels);
    const size_t raw_size = (stride + 1) * size_t(image.height);
    std::vector<uint8_t> raw(raw_size);
    for (int y = 0; y < image.height; y++) {
        uint8_t* line = raw.data() + size_t(y) * (stride + 1);
        line[0] = 0;  // filter = None
        std::memcpy(line + 1,
            image.data.data() + size_t(y) * stride,
            stride);
    }

    // 2. Zlib-сжатие (compress() даёт zlib-формат с заголовком —
    //    именно то, что требует PNG для IDAT)
    uLong compressed_bound = compressBound(uLong(raw_size));
    std::vector<uint8_t> compressed(compressed_bound);
    uLong compressed_size = compressed_bound;
    if (compress(compressed.data(), &compressed_size,
        raw.data(), uLong(raw_size)) != Z_OK) {
        logger.error("Zlib compression error: '{}'.", path.string());
        return false;
    }
    compressed.resize(compressed_size);

    // 3. Сборка PNG: сигнатура + IHDR + IDAT + IEND
    std::vector<uint8_t> png;
    png.reserve(8 + 25 + 12 + compressed.size() + 12);

    constexpr uint8_t SIG[8] = { 0x89, 'P','N','G', 0x0D, 0x0A, 0x1A, 0x0A };
    png.insert(png.end(), SIG, SIG + 8);

    // IHDR: 13 байт данных
    uint8_t ihdr[13];
    writeU32BigEndian(ihdr, uint32_t(image.width));
    writeU32BigEndian(ihdr + 4, uint32_t(image.height));
    ihdr[8] = 8;   // bit depth
    ihdr[9] = 6;   // color type: 6 = RGBA
    ihdr[10] = 0;   // compression method: 0 = deflate
    ihdr[11] = 0;   // filter method: 0 = adaptive
    ihdr[12] = 0;   // interlace: 0 = none
    writeChunk(png, "IHDR", ihdr, 13);

    writeChunk(png, "IDAT", compressed.data(), compressed.size());
    writeChunk(png, "IEND", nullptr, 0);

    std::string blob(reinterpret_cast<const char*>(png.data()), png.size());
    return io::writeFile(path, blob);
}
