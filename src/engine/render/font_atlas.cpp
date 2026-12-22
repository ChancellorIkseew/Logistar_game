#include "font_atlas.hpp"
//
#include <cstdint>
#include <filesystem>
#include <array>
#include <unordered_map>
#include <vector>
#define STB_TRUETYPE_IMPLEMENTATION
#include <stb/stb_truetype.h>

#include "gl_backend.hpp"
#include "image.hpp"
#include "engine/io/io.hpp"
#include "texture_2d.hpp"

FontAtlas buildFontAtlas(const std::filesystem::path& ttfPath, float fontPixelHeight, int atlasSize) {
    // 1. Читаем .ttf файл в память (можно использовать ваш io или std::ifstream)
    const std::string ttfBuffer = io::readFile(ttfPath); // или аналог чтения байтов
    const unsigned char* blobPtr = reinterpret_cast<const unsigned char*>(ttfBuffer.data());

    // 2. Получаем вертикальные метрики шрифта (нужны для переноса строк и выравнивания)
    stbtt_fontinfo fontInfo;
    stbtt_InitFont(&fontInfo, blobPtr, 0);
    float scale = stbtt_ScaleForPixelHeight(&fontInfo, fontPixelHeight);
    int rawAscent, rawDescent, rawLineGap;
    stbtt_GetFontVMetrics(&fontInfo, &rawAscent, &rawDescent, &rawLineGap);

    // 3. Определяем диапазоны символов: Латиница + Кириллица
    // ASCII: 32..126 (95 символов)
    std::array<stbtt_packedchar, 95> asciiChars = {};
    // Основная кириллица (А-я): U+0410..U+044F (64 символа)
    std::array<stbtt_packedchar, 64> cyrillicChars = {};
    // Буквы 'Ё' (U+0401) и 'ё' (U+0451) идут отдельно от основного блока!
    stbtt_packedchar yoUpper{}, yoLower{};

    stbtt_pack_range ranges[4] = {};
    ranges[0] = { fontPixelHeight, 32,   nullptr, 95, asciiChars.data(),    0, 0 };
    ranges[1] = { fontPixelHeight, 1040, nullptr, 64, cyrillicChars.data(), 0, 0 };
    ranges[2] = { fontPixelHeight, 1025, nullptr, 1,  &yoUpper,             0, 0 };
    ranges[3] = { fontPixelHeight, 1105, nullptr, 1,  &yoLower,             0, 0 };

    // 4. Выделяем одноканальный буфер под атлас и упаковываем глифы
    std::vector<uint8_t> bitmap(atlasSize * atlasSize, 0);
    stbtt_pack_context packCtx;

    // Последний параметр (padding = 4) защищает от артефактов при билинейном масштабировании
    stbtt_PackBegin(&packCtx, bitmap.data(), atlasSize, atlasSize, 0, 4, nullptr);

    // Опционально: oversampling (2x2) делает края еще более гладкими при скейлинге
    stbtt_PackSetOversampling(&packCtx, 2, 2);

    stbtt_PackFontRanges(&packCtx, blobPtr, 0, ranges, 4);
    stbtt_PackEnd(&packCtx);


    Image atlasImage(atlasSize, atlasSize, 1, std::move(bitmap));
    std::unordered_map<char32_t, stbtt_packedchar> glyphs;

    // 5. Переносим данные в словарь для быстрого поиска при рендере
    for (int i = 0; i < 95; ++i)
        glyphs[static_cast<char32_t>(32 + i)] = asciiChars[i];
    for (int i = 0; i < 64; ++i)
        glyphs[static_cast<char32_t>(1040 + i)] = cyrillicChars[i];
    glyphs[1025] = yoUpper;
    glyphs[1105] = yoLower; // не принимает Ё, считает за два символа, а не один

    return FontAtlas{
        .texture = Texture2D(atlasImage, ScaleMode::linear_smooth_mip, WrapMode::clamp_to_edge),
        .pixelHeight = fontPixelHeight,
        .ascent = rawAscent * scale,
        .descent = rawDescent * scale,
        .lineGap = rawLineGap * scale,
        .glyphs = std::move(glyphs)
    };
}
