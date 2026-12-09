#include "font.hpp"
#include "scroller_font_data.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace xmas {

namespace {

inline uint32_t hashU32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

inline uint8_t clampU8(float v) {
    return static_cast<uint8_t>(std::clamp(v, 0.0f, 255.0f));
}

inline bool sampleMask48(int g, int gx, int gy) {
    if (gx < 0 || gx >= kScrollerFontSize || gy < 0 || gy >= kScrollerFontSize) return false;
    uint8_t byteVal = kScrollerFontMasks[g][gy * kScrollerFontRowBytes + (gx >> 3)];
    return (byteVal & (0x80u >> (gx & 7))) != 0;
}

} // namespace

int FontAtlas::codepointToIndex(uint32_t cp) const {
    if (cp >= 32 && cp <= 95) return static_cast<int>(cp - 32);
    if (cp >= 'a' && cp <= 'z') return static_cast<int>((cp - 32) - 32);
    if (cp == 0x00C6 || cp == 0x00E6) return 64; // Æ / æ
    if (cp == 0x00D8 || cp == 0x00F8) return 65; // Ø / ø
    if (cp == 0x00C5 || cp == 0x00E5) return 66; // Å / å
    // Common Latin accented fallbacks (e.g. "Pouët" -> "POUET")
    if (cp == 0x00C8 || cp == 0x00C9 || cp == 0x00CA || cp == 0x00CB ||
        cp == 0x00E8 || cp == 0x00E9 || cp == 0x00EA || cp == 0x00EB) return 'E' - 32;
    return 0; // space fallback
}

FontAtlas::GlyphUV FontAtlas::getGlyphUV(int idx) const {
    if (idx < 0 || idx >= kScrollerFontCount) idx = 0;
    int cx = idx % static_cast<int>(cols);
    int cy = idx / static_cast<int>(cols);
    // Inset by half a texel so linear filtering never bleeds neighboring glyph cells
    float u0 = (static_cast<float>(cx * cellW) + 0.5f) / static_cast<float>(width);
    float v0 = (static_cast<float>(cy * cellH) + 0.5f) / static_cast<float>(height);
    float u1 = (static_cast<float>((cx + 1) * cellW) - 0.5f) / static_cast<float>(width);
    float v1 = (static_cast<float>((cy + 1) * cellH) - 0.5f) / static_cast<float>(height);
    return {u0, v0, u1, v1};
}

std::vector<uint32_t> decodeUtf8Upper(const std::string& utf8) {
    std::vector<uint32_t> out;
    size_t i = 0;
    while (i < utf8.size()) {
        uint8_t c = static_cast<uint8_t>(utf8[i]);
        uint32_t cp = 0;
        if (c < 0x80) {
            cp = c;
            i += 1;
        } else if ((c & 0xE0) == 0xC0 && i + 1 < utf8.size()) {
            cp = ((c & 0x1F) << 6) | (static_cast<uint8_t>(utf8[i + 1]) & 0x3F);
            i += 2;
        } else if ((c & 0xF0) == 0xE0 && i + 2 < utf8.size()) {
            cp = ((c & 0x0F) << 12) | ((static_cast<uint8_t>(utf8[i + 1]) & 0x3F) << 6)
               | (static_cast<uint8_t>(utf8[i + 2]) & 0x3F);
            i += 3;
        } else {
            i += 1;
            continue;
        }
        if (cp == '\r') continue;
        if (cp == '\n' || cp == '\t') cp = ' ';
        if (cp >= 'a' && cp <= 'z') cp -= 32;
        if (cp == 0x00E6) cp = 0x00C6;
        if (cp == 0x00F8) cp = 0x00D8;
        if (cp == 0x00E5) cp = 0x00C5;
        out.push_back(cp);
    }
    return out;
}

FontAtlas buildSnowyFontAtlas() {
    FontAtlas atlas;
    atlas.width  = 1024;
    atlas.height = 512;
    atlas.cellW  = 64;
    atlas.cellH  = 84;
    atlas.cols   = 16;
    atlas.rows   = 5;
    atlas.rgba.assign(atlas.width * atlas.height * 4, 0);

    const int cw   = static_cast<int>(atlas.cellW);
    const int ch   = static_cast<int>(atlas.cellH);
    const int offX = (cw - kScrollerFontSize) / 2; // 8 px padding left/right
    const int offY = 20;                           // 20 px top snow headroom, 16 px bottom icicles

    std::vector<uint8_t> body(cw * ch);
    std::vector<uint8_t> snow(cw * ch);
    std::vector<uint8_t> icicle(cw * ch);
    std::vector<uint8_t> outline(cw * ch);

    for (int g = 0; g < kScrollerFontCount; ++g) {
        std::fill(body.begin(),    body.end(),    0);
        std::fill(snow.begin(),    snow.end(),    0);
        std::fill(icicle.begin(),  icicle.end(),  0);
        std::fill(outline.begin(), outline.end(), 0);

        // Proportional advance width in cellW units (clean kerning for I/!/./- vs M/W/Æ!)
        if (g == 0) {
            atlas.glyphAdvance[g] = 0.42f;
        } else {
            float w = static_cast<float>(kScrollerFontWidth[g]);
            atlas.glyphAdvance[g] = std::clamp((w + 9.0f) / static_cast<float>(cw), 0.36f, 0.90f);
        }

        // 1. Copy crisp high-res 48x48 custom font glyph into centered cell
        for (int gy = 0; gy < kScrollerFontSize; ++gy) {
            for (int gx = 0; gx < kScrollerFontSize; ++gx) {
                if (sampleMask48(g, gx, gy)) {
                    body[(offY + gy) * cw + (offX + gx)] = 1;
                }
            }
        }

        // 2. Pile a tasteful soft blanket of SNOW on upward-facing top edges of every letter!
        //    ("der må stadig gerne komme lidt sne på bogstaverne" — crisp & festive without hiding letters!)
        for (int x = 3; x < cw - 3; ++x) {
            for (int y = 6; y < ch - 10; ++y) {
                if (body[y * cw + x] && !body[(y - 1) * cw + x]) {
                    // Only pile snow where sky above is genuinely open (at least 7px clear)
                    bool openSky = true;
                    for (int sy = 1; sy <= 7; ++sy) {
                        if (y - sy >= 0 && body[(y - sy) * cw + x]) {
                            openSky = false;
                            break;
                        }
                    }
                    if (!openSky) continue;

                    // Keep the ring on 'Å' cleanly recognizable with a slightly lighter dusting
                    bool isAaRing = (g == 66 && y < offY + 14);
                    uint32_t h = hashU32(static_cast<uint32_t>(g * 131 + x * 17 + y * 31));
                    float wave = 0.5f + 0.5f * std::sin(x * 0.32f + g * 1.1f);
                    int moundUp = isAaRing ? 2 : (3 + static_cast<int>(wave * 2.6f));
                    int drapeDn = isAaRing ? 1 : (2 + static_cast<int>(h % 3));

                    for (int dy = -moundUp; dy <= drapeDn; ++dy) {
                        for (int dx = -2; dx <= 2; ++dx) {
                            int nx = x + dx;
                            int ny = y + dy;
                            if (nx < 2 || nx >= cw - 2 || ny < 2 || ny >= ch - 2) continue;
                            // Smooth rounded pillow profile for soft snow mounds
                            float rx = static_cast<float>(dx) / 2.2f;
                            float ry = (dy < 0)
                                     ? (static_cast<float>(-dy) / static_cast<float>(moundUp + 0.6f))
                                     : (static_cast<float>(dy)  / static_cast<float>(drapeDn + 0.7f));
                            if (rx * rx + ry * ry > 1.12f) continue;

                            uint8_t val = static_cast<uint8_t>(std::clamp(255 - (dy + moundUp) * 14, 130, 255));
                            if (val > snow[ny * cw + nx]) {
                                snow[ny * cw + nx] = val;
                            }
                        }
                    }
                }
            }
        }

        // 3. Delicate crystalline ICICLES hanging subtly from bottom edges
        for (int x = 5; x < cw - 5; x += 4) {
            for (int y = offY + 10; y < ch - 11; ++y) {
                if (body[y * cw + x] && !body[(y + 1) * cw + x]) {
                    uint32_t h = hashU32(static_cast<uint32_t>(g * 977 + x * 53 + y * 13));
                    if ((h % 100) < 32) {
                        int len = 4 + static_cast<int>(h % 6);
                        for (int k = 1; k <= len; ++k) {
                            if (y + k < ch - 2 && !body[(y + k) * cw + x]) {
                                uint8_t aVal = static_cast<uint8_t>(255 - (k * 205) / (len + 1));
                                icicle[(y + k) * cw + x] = std::max(icicle[(y + k) * cw + x], aVal);
                                // Slightly wider base on upper half of icicle
                                if (k <= len / 2 && x + 1 < cw - 2 && !body[(y + k) * cw + (x + 1)]) {
                                    icicle[(y + k) * cw + (x + 1)] = std::max(icicle[(y + k) * cw + (x + 1)],
                                                                              static_cast<uint8_t>(aVal * 0.72f));
                                }
                            }
                        }
                    }
                }
            }
        }

        // 4. Crisp 2px dark midnight outline + subtle drop shadow around body + snow
        for (int y = 2; y < ch - 2; ++y) {
            for (int x = 2; x < cw - 2; ++x) {
                if (body[y * cw + x] || snow[y * cw + x]) continue;
                int bestDistSq = 99;
                for (int dy = -3; dy <= 2; ++dy) {
                    for (int dx = -3; dx <= 2; ++dx) {
                        int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && nx < cw && ny >= 0 && ny < ch) {
                            if (body[ny * cw + nx] || snow[ny * cw + nx]) {
                                // Bias slightly toward bottom-right for subtle drop shadow
                                int d2 = dx * dx + dy * dy;
                                if (d2 < bestDistSq) bestDistSq = d2;
                            }
                        }
                    }
                }
                if (bestDistSq <= 5) {
                    outline[y * cw + x] = (bestDistSq <= 2) ? 235 : 155;
                }
            }
        }

        // 5. Composite final crisp festive RGBA pixels into atlas cell
        int cellOriginX = (g % static_cast<int>(atlas.cols)) * cw;
        int cellOriginY = (g / static_cast<int>(atlas.cols)) * ch;

        for (int y = 0; y < ch; ++y) {
            for (int x = 0; x < cw; ++x) {
                int idx = y * cw + x;
                uint8_t r = 0, gr = 0, b = 0, a = 0;

                if (snow[idx] > 0) {
                    // Sparkling white snow cap with soft icy-blue underside
                    bool isBottomSnow = (y + 2 < ch && snow[(y + 2) * cw + x] == 0);
                    bool isTopSnow    = (y >= 2 && snow[(y - 2) * cw + x] == 0);
                    float shade = static_cast<float>(snow[idx]) / 255.0f;
                    if (isBottomSnow) {
                        r  = clampU8(174.0f + 35.0f * shade);
                        gr = clampU8(218.0f + 28.0f * shade);
                        b  = 255;
                    } else if (isTopSnow) {
                        r = 255; gr = 255; b = 255;
                    } else {
                        r  = clampU8(230.0f + 25.0f * shade);
                        gr = clampU8(244.0f + 11.0f * shade);
                        b  = 255;
                    }
                    a = 255;
                } else if (body[idx] > 0) {
                    // Rich festive gold-to-amber-to-crimson chrome gradient matching the carousel!
                    float t = std::clamp(static_cast<float>(y - (offY + 3)) / 40.0f, 0.0f, 1.0f);
                    float fr, fg, fb;
                    if (t < 0.48f) {
                        float k = t / 0.48f;
                        fr = 255.0f;
                        fg = 238.0f * (1.0f - k) + 178.0f * k;
                        fb = 122.0f * (1.0f - k) + 38.0f * k;
                    } else {
                        float k = (t - 0.48f) / 0.52f;
                        fr = 255.0f * (1.0f - k) + 206.0f * k;
                        fg = 178.0f * (1.0f - k) + 38.0f * k;
                        fb = 38.0f  * (1.0f - k) + 32.0f * k;
                    }
                    // Subtle gleaming metallic left-edge highlight bevel
                    float bevel = (x >= 2 && !body[y * cw + (x - 2)]) ? 26.0f : 0.0f;
                    r  = clampU8(fr + bevel);
                    gr = clampU8(fg + bevel * 0.8f);
                    b  = clampU8(fb + bevel * 0.45f);
                    a  = 255;
                } else if (icicle[idx] > 0) {
                    float f = icicle[idx] / 255.0f;
                    r  = clampU8(190.0f + 65.0f * f);
                    gr = clampU8(232.0f + 23.0f * f);
                    b  = 255;
                    a  = clampU8(120.0f + 125.0f * f);
                } else if (outline[idx] > 0) {
                    r = 10; gr = 16; b = 38; a = outline[idx];
                }

                size_t dst = (static_cast<size_t>(cellOriginY + y) * atlas.width
                            + static_cast<size_t>(cellOriginX + x)) * 4;
                atlas.rgba[dst + 0] = r;
                atlas.rgba[dst + 1] = gr;
                atlas.rgba[dst + 2] = b;
                atlas.rgba[dst + 3] = a;
            }
        }
    }

    return atlas;
}

} // namespace xmas
