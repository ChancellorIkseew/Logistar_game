#include <cstdint>
#include <filesystem>
#include <unordered_map>
#include "gl_backend.hpp"
#include "texture_2d.hpp"
#include <stb/stb_truetype.h>

struct FontAtlas {
    Texture2D texture;
    float pixelHeight = 0.f;
    float ascent = 0.f;
    float descent = 0.f;
    float lineGap = 0.f;

    // Храним метрики каждого символа по его Unicode codepoint (char32_t)
    std::unordered_map<char32_t, stbtt_packedchar> glyphs;
};

FontAtlas buildFontAtlas(const std::filesystem::path& ttfPath, float fontPixelHeight, int atlasSize = 1024);
