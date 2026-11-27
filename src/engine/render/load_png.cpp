
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <stdexcept>
#include <cmath>
#include <bit>
#include <ZLIB/zlib.h>
#include "engine/io/archive.hpp"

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

// ---------- результат ----------
struct PNGImage {
    int width;
    int height;
    int channels; // 1 (gray), 2 (gray+α), 3 (RGB), 4 (RGBA)
    std::vector<uint8_t> data;
};

// ---------- главная функция ----------
PNGImage loadPNG(const std::string& blob) {
    // 1. Проверка сигнатуры PNG
    constexpr uint8_t SIGNATURE[8] = { 0x89, 'P','N','G', 0x0D, 0x0A, 0x1A, 0x0A };
    if (blob.size() < 8 || std::memcmp(blob.data(), SIGNATURE, 8) != 0)
        throw std::runtime_error("не PNG");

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
            if (bit_depth != 8)
                throw std::runtime_error("поддерживается только 8-бит");
            if (data[12] != 0)
                throw std::runtime_error("interlace не поддерживается");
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
        throw std::runtime_error("color type не поддерживается (palette пропущен)");
    }

    // 4. zlib-декомпрессия/*
    const size_t stride = size_t(width) * channels;
    const size_t raw_size = (stride + 1) * height;   // +1 байт на фильтр в каждой строке
    std::vector<uint8_t> raw(raw_size);
    uLong out_len = uLong(raw_size);
    if (uncompress(raw.data(), &out_len, idat.data(), uLong(idat.size())) != Z_OK)
        throw std::runtime_error("zlib: ошибка декомпрессии");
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
            case 0: v = x;                 break;   // None
            case 1: v = x + a;              break;   // Sub
            case 2: v = x + b;              break;   // Up
            case 3: v = x + (a + b) / 2;    break;   // Average
            case 4: v = x + paeth(a, b, c); break;   // Paeth
            default: throw std::runtime_error("неизвестный тип фильтра");
            }
            dst[i] = uint8_t(v & 0xFF);   // mod 256
        }
    }

    return PNGImage{ width, height, channels, std::move(pixels) };
}
/*
#include "engine/coords/pixel_coord.hpp"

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
*/
