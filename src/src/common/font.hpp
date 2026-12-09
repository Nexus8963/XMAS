#pragma once

#include <array>
#include <cstdint>
#include <vector>
#include <string>

namespace xmas {

struct FontAtlas {
    uint32_t width  = 1024;
    uint32_t height = 512;
    uint32_t cellW  = 64;
    uint32_t cellH  = 84;
    uint32_t cols   = 16;
    uint32_t rows   = 5;
    std::vector<uint8_t> rgba; // width * height * 4 (RGBA8)
    std::array<float, 67> glyphAdvance{}; // Proportional horizontal advance in cellW units

    struct GlyphUV {
        float u0, v0, u1, v1;
    };

    // Maps UTF-8 codepoint (ASCII 32..126 + Danish Æ/Ø/Å/æ/ø/å) to atlas index
    int codepointToIndex(uint32_t cp) const;
    GlyphUV getGlyphUV(int glyphIndex) const;
};

// Generates a high-res bold demoscene font texture with snow piled on top of
// every character, tiny blue-white icicles hanging underneath, warm gold-to-red
// festive metallic fill, and crisp dark outline!
FontAtlas buildSnowyFontAtlas();

// Decode a UTF-8 string into Unicode codepoints (uppercasing Danish letters too)
std::vector<uint32_t> decodeUtf8Upper(const std::string& utf8);

} // namespace xmas
