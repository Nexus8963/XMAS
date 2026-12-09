#include "scene.hpp"
#include "chiptune.hpp"
#include "../../include/config.hpp"
#include <cmath>
#include <algorithm>

namespace xmas {

namespace {

inline float hashFloat(uint32_t n) {
    n = (n << 13u) ^ n;
    n = n * (n * n * 15731u + 789221u) + 1376312589u;
    return static_cast<float>(n & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

void pushQuad2D(std::vector<Vertex2D>& verts,
                float x0, float y0, float x1, float y1,
                float u0, float v0, float u1, float v1,
                const Vec4& cTop, const Vec4& cBot) {
    Vertex2D tl{{x0, y1}, {u0, v0}, {cTop.x, cTop.y, cTop.z, cTop.w}};
    Vertex2D tr{{x1, y1}, {u1, v0}, {cTop.x, cTop.y, cTop.z, cTop.w}};
    Vertex2D bl{{x0, y0}, {u0, v1}, {cBot.x, cBot.y, cBot.z, cBot.w}};
    Vertex2D br{{x1, y0}, {u1, v1}, {cBot.x, cBot.y, cBot.z, cBot.w}};
    // CCW in NDC (+Y up): tl -> bl -> br, tl -> br -> tr
    verts.push_back(tl);
    verts.push_back(bl);
    verts.push_back(br);
    verts.push_back(tl);
    verts.push_back(br);
    verts.push_back(tr);
}

} // namespace

DemoScene::DemoScene() = default;

void DemoScene::init(const FontAtlas& font, const std::string& scrollerTextUtf8) {
    m_font = &font;
    m_glyphIndices.clear();
    m_glyphOffsets.clear();
    auto cps = decodeUtf8Upper(scrollerTextUtf8);
    m_glyphIndices.reserve(cps.size());
    m_glyphOffsets.reserve(cps.size());
    std::string upperText;
    upperText.reserve(cps.size());
    float cursor = 0.0f;
    for (uint32_t cp : cps) {
        int g = font.codepointToIndex(cp);
        float adv = font.glyphAdvance[static_cast<size_t>(g)];
        m_glyphIndices.push_back(g);
        m_glyphOffsets.push_back(cursor + adv * 0.5f); // center X of this glyph in cellW units
        upperText.push_back((cp >= 32u && cp < 127u) ? static_cast<char>(cp) : ' ');
        cursor += adv;
    }
    if (m_glyphIndices.empty()) {
        m_glyphIndices.push_back(0);
        m_glyphOffsets.push_back(0.25f);
        cursor = 0.5f;
    }
    m_totalTextAdvance = std::max(cursor, 0.5f);

    // Locate exact story beats in the scroller text so the bright sky star stays 100% synced!
    m_story = StarStoryBeats{};
    auto findPhraseAdv = [&](const char* phrase, float& outAdv) -> bool {
        size_t pos = upperText.find(phrase);
        if (pos == std::string::npos || pos >= m_glyphOffsets.size()) return false;
        outAdv = m_glyphOffsets[pos];
        return true;
    };
    bool ok = true;
    ok &= findPhraseAdv("NO LONGER SHONE",           m_story.dimStart);
    ok &= findPhraseAdv("A LITTLE DIMMER",           m_story.dimEnd);
    ok &= findPhraseAdv("STREAK OF LIGHT",           m_story.fallStart);
    ok &= findPhraseAdv("A STAR!",                   m_story.fallEnd);
    ok &= findPhraseAdv("TRAPPED IN A SNOWDRIFT",    m_story.foundPos);
    ok &= findPhraseAdv("GLOWED A LITTLE BRIGHTER",  m_story.help1Pos);
    ok &= findPhraseAdv("SHONE EVEN MORE BRIGHTLY",  m_story.help2Pos);
    ok &= findPhraseAdv("SPARKLED ALMOST",           m_story.help3Pos);
    ok &= findPhraseAdv("SLOWLY ROSE INTO THE AIR",  m_story.riseStart);
    ok &= findPhraseAdv("AMONG THE OTHER STARS",     m_story.riseEnd);
    ok &= findPhraseAdv("BRIGHTER THAN EVER BEFORE", m_story.brighterPos);
    ok &= findPhraseAdv("ONE FINAL TWINKLE",         m_story.twinklePos);
    if (!findPhraseAdv("MERRY CHRISTMAS", m_story.outroPos)) {
        m_story.outroPos = std::min(m_totalTextAdvance - 5.0f, m_story.twinklePos + 40.0f);
    }
    m_story.valid = ok
                 && (m_story.dimStart < m_story.dimEnd)
                 && (m_story.dimEnd < m_story.fallStart)
                 && (m_story.fallStart < m_story.fallEnd)
                 && (m_story.fallEnd < m_story.riseStart)
                 && (m_story.riseStart < m_story.riseEnd)
                 && (m_story.riseEnd < m_story.brighterPos)
                 && (m_story.brighterPos < m_story.twinklePos);

    // Generate 115 3D Crystalline Snowflakes across Hero foreground, mid, and background layers
    m_flakes.clear();
    m_flakes.reserve(116);

    // 1) 16 Hero Close-Up 3D Snowflakes drifting in front of the carousel so their classic
    //    6-fold hexagonal 3D crystal structure is vividly visible up close!
    //    Keep them slightly favoring left/right/upper lanes so they frame (not hide!) the carousel.
    for (int i = 0; i < 16; ++i) {
        uint32_t s = static_cast<uint32_t>(i * 97 + 13);
        SnowflakeInstance f{};
        f.variant   = static_cast<uint8_t>(i % 4);
        f.isHero    = true;
        // Spread nicely across screen width (-4.2 .. +4.2) with gentle clustering toward framing sides
        float rawX  = hashFloat(s + 1) * 2.0f - 1.0f;
        float sideBias = (i % 5 == 0) ? rawX * 1.6f : ((rawX >= 0.0f ? 1.0f : -1.0f) * (1.85f + std::fabs(rawX) * 2.8f));
        f.baseX     = sideBias;
        f.baseY     = hashFloat(s + 2) * 8.0f - 4.0f;
        f.z         = 4.25f + hashFloat(s + 3) * 1.95f; // close-up Hero crystals framing the carousel!
        f.scale     = 0.28f + hashFloat(s + 4) * 0.18f; // crisp close-up crystal size!
        f.fallSpeed = 0.42f + hashFloat(s + 5) * 0.28f;
        f.swayAmp   = 0.28f + hashFloat(s + 6) * 0.30f;
        f.swayFreq  = 0.45f + hashFloat(s + 7) * 0.55f;
        f.phase     = hashFloat(s + 8) * TWO_PI;
        f.rotSpeedX = (hashFloat(s + 9)  - 0.5f) * 1.15f;
        f.rotSpeedY = (hashFloat(s + 10) - 0.5f) * 1.35f;
        f.rotSpeedZ = (hashFloat(s + 11) - 0.5f) * 0.90f;
        m_flakes.push_back(f);
    }

    // 2) 100 Midground & Background 3D Snowflakes creating lush winter snowfall depth
    for (int i = 0; i < 100; ++i) {
        uint32_t s = static_cast<uint32_t>(i * 151 + 1009);
        SnowflakeInstance f{};
        f.variant   = static_cast<uint8_t>(i % 4);
        f.isHero    = false;
        f.z         = -5.2f + hashFloat(s + 3) * 8.2f; // -5.2 to +3.0
        // Avoid spawning right inside the carousel core
        float spread = 5.5f + (3.2f - f.z) * 0.72f;
        f.baseX     = (hashFloat(s + 1) * 2.0f - 1.0f) * spread;
        f.baseY     = hashFloat(s + 2) * 11.0f - 5.5f;
        f.scale     = 0.11f + hashFloat(s + 4) * 0.14f;
        f.fallSpeed = 0.55f + hashFloat(s + 5) * 0.65f;
        f.swayAmp   = 0.22f + hashFloat(s + 6) * 0.45f;
        f.swayFreq  = 0.50f + hashFloat(s + 7) * 0.85f;
        f.phase     = hashFloat(s + 8) * TWO_PI;
        f.rotSpeedX = (hashFloat(s + 9)  - 0.5f) * 1.8f;
        f.rotSpeedY = (hashFloat(s + 10) - 0.5f) * 1.8f;
        f.rotSpeedZ = (hashFloat(s + 11) - 0.5f) * 1.4f;
        m_flakes.push_back(f);
    }
}

void DemoScene::buildFrame(double timeSeconds, uint32_t width, uint32_t height, FrameData& out) const {
    out.draws.clear();
    out.scrollerBgVerts.clear();
    out.scrollerTextVerts.clear();

    const float time = static_cast<float>(timeSeconds);
    float aspect = (height > 0) ? (static_cast<float>(width) / static_cast<float>(height)) : (16.0f / 9.0f);

    // Compute monotonic integrated Goa-phase time in double precision so speeds stay
    // 100% locked to the music across arbitrarily many loops with ZERO drift!
    const MusicSyncState sync = evaluateMusicSync(timeSeconds);
    const float goa   = sync.goaEnergy;
    const float beat  = sync.beatPulse;
    const float build = sync.buildup;

    double fullCycles = std::floor(std::max(0.0, timeSeconds) / MUSIC_CYCLE_DURATION);
    double remT       = std::fmod(std::max(0.0, timeSeconds), MUSIC_CYCLE_DURATION);
    double remGoa     = std::max(0.0, remT - MUSIC_GOA_DROP_TIME);
    float  goaAccum   = static_cast<float>(fullCycles * MUSIC_GOA_DURATION + remGoa);

    // Smoothly accelerated animation clocks during the Goa Trance section
    float carouselClock = time + goaAccum * 1.15f; // ~2.15x carousel speed during Goa!
    float snowClock     = time + goaAccum * 0.70f; // ~1.70x lively swirling snowfall!
    float scrollClock   = time + goaAccum * 0.48f; // ~1.48x punchier scroller speed!

    // ========================================================================
    //  Camera: Gentle cinematic orbit -> livelier beat-synced sway during Goa Trance!
    // ========================================================================
    float camSwayX = std::sin(time * 0.22f + goaAccum * 0.35f) * (0.78f + 0.45f * goa);
    float camSwayY = 1.68f + std::sin(time * 0.31f + goaAccum * 0.45f) * (0.20f + 0.14f * goa)
                   + beat * goa * 0.06f;
    float camDist  = 10.15f + std::cos(time * 0.19f + goaAccum * 0.30f) * 0.28f
                   - beat * goa * 0.18f; // subtle rhythmic zoom punch on Goa kick!
    Vec3 eye       = {camSwayX, camSwayY, camDist};
    Vec3 target    = {0.0f, 0.34f, 0.0f}; // frames village square, carousel & star cleanly above scroller!

    Mat4 view = Mat4::lookAt(eye, target, {0.0f, 1.0f, 0.0f});
    Mat4 proj = Mat4::perspectiveZO(42.0f * PI / 180.0f, aspect, 0.2f, 65.0f);

    out.uniforms.viewProj   = proj * view;
    out.uniforms.cameraPos  = {eye.x, eye.y, eye.z, time};
    // Pack goaEnergy + subtle beat pulse into screenInfo.w for the sky/aurora shaders!
    out.uniforms.screenInfo = {static_cast<float>(width), static_cast<float>(height),
                               aspect, goa * (0.78f + 0.32f * beat) + build * 0.28f};

    // ========================================================================
    //  Story-Synchronized Bright Sky Star Evaluation (locked to scroller text!)
    // ========================================================================
    float starBright     = 1.0f;
    float starOffX       = 0.0f;
    float starOffY       = 0.0f;
    float twinkleBoost   = 0.0f;
    float streakLen      = 0.0f;
    float streakDirX     = 0.0f;
    float streakDirY     = 1.0f;
    float heavensBoost   = 0.0f;
    float littleStarGlow = 0.0f; // > 0 when the fallen little star is glowing in the snowy forest!
    float starEventFocus = 0.0f; // > 0 when star is falling or rising (Emil gazes up in wonder!)

    if (m_story.valid && m_font && width > 0 && height > 0) {
        auto smooth01 = [](float a, float b, float x) -> float {
            float t = std::clamp((x - a) / std::max(b - a, 0.001f), 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        };

        float glyphH_px   = static_cast<float>(height) * 0.145f;
        float glyphW_px   = glyphH_px * (static_cast<float>(m_font->cellW) / static_cast<float>(m_font->cellH));
        float glyphW_ndc  = (glyphW_px / static_cast<float>(width)) * 2.0f;
        float totalW_ndc  = m_totalTextAdvance * glyphW_ndc;
        float speedNdc    = (SCROLLER_SPEED * (static_cast<float>(height) / 720.0f) / static_cast<float>(width)) * 2.0f;
        float scrollOff   = std::fmod(scrollClock * speedNdc + 0.55f, std::max(totalW_ndc, 0.001f));
        // Reading point: just slightly right of center (xCenter ≈ +0.20) so visual beats hit as you read them!
        float adv = std::fmod((scrollOff + 0.20f) / std::max(glyphW_ndc, 1e-5f), m_totalTextAdvance);
        if (adv < 0.0f) adv += m_totalTextAdvance;

        if (adv < m_story.dimStart) {
            // Opening: star shines steadily & brightly in the upper-right night sky
            starBright = 1.0f;
        } else if (adv < m_story.fallStart) {
            // "no longer shone as brilliantly as before. Each evening it seemed a little dimmer."
            float d = smooth01(m_story.dimStart, m_story.dimEnd, adv);
            starBright = lerp(1.0f, 0.22f, d);
        } else if (adv < m_story.fallEnd + 3.5f) {
            // "suddenly saw a streak of light falling behind the old forest. A star!"
            float u = std::clamp((adv - m_story.fallStart) / std::max((m_story.fallEnd + 3.5f) - m_story.fallStart, 0.5f), 0.0f, 1.0f);
            float f = u * u * 0.62f + u * 0.38f;
            // Streak diagonally down-right/down into the open pine forest behind the right house (clear of carousel!)
            float dx = -0.045f * aspect;
            float dy = -0.34f;
            starOffX = dx * f;
            starOffY = dy * f;
            float invLen = 1.0f / std::sqrt(dx * dx + dy * dy);
            streakDirX = -dx * invLen; // tail trails back up behind the falling star
            streakDirY = -dy * invLen;
            streakLen  = 0.24f * std::sin(u * PI);
            starBright = (0.35f + 1.20f * std::sin(u * PI)) * (1.0f - smooth01(0.75f, 1.0f, u));
            starEventFocus = std::sin(u * PI);
        } else if (adv < m_story.riseStart) {
            // Star is MISSING from the upper-right sky!
            // Meanwhile, deep in the snowy forest edge it flickers weakly -> grows brighter with each act of kindness!
            starBright = 0.0f;
            if (adv >= m_story.foundPos - 3.0f) {
                float baseFound = smooth01(m_story.foundPos - 3.0f, m_story.foundPos + 4.0f, adv) * 0.28f;
                float boost1    = smooth01(m_story.help1Pos - 2.0f, m_story.help1Pos + 5.0f, adv) * 0.30f;
                float boost2    = smooth01(m_story.help2Pos - 2.0f, m_story.help2Pos + 5.0f, adv) * 0.34f;
                float boost3    = smooth01(m_story.help3Pos - 2.0f, m_story.help3Pos + 5.0f, adv) * 0.42f;
                littleStarGlow  = baseFound + boost1 + boost2 + boost3;
            }
        } else if (adv < m_story.riseEnd) {
            // "the star slowly rose into the air. Higher and higher it climbed until it found its place..."
            float u = std::clamp((adv - m_story.riseStart) / std::max(m_story.riseEnd - m_story.riseStart, 1.0f), 0.0f, 1.0f);
            float e = u * u * (3.0f - 2.0f * u);
            float dx = -0.045f * aspect;
            float dy = -0.34f;
            starOffX = dx * (1.0f - e);
            starOffY = dy * (1.0f - e);
            float invLen = 1.0f / std::sqrt(dx * dx + dy * dy);
            streakDirX = dx * invLen; // soft golden shimmer trails below the rising star
            streakDirY = dy * invLen;
            streakLen  = 0.14f * std::sin(u * PI);
            starBright = lerp(0.55f, 1.38f, e) * smooth01(0.0f, 0.14f, u);
            littleStarGlow = (1.0f - smooth01(0.0f, 0.25f, u)) * 1.34f;
            starEventFocus = std::sin(u * PI);
        } else {
            // "Suddenly, the heavens shone brighter than ever before." -> "one final twinkle down to Emil."
            float climax = smooth01(m_story.brighterPos - 3.0f, m_story.brighterPos + 5.0f, adv);
            float settle = smooth01(m_story.outroPos + 12.0f, m_totalTextAdvance - 12.0f, adv);

            // Radiant surge on "brighter than ever before", then warm joyful glow easing back to 1.0 before loop
            float baseGlow = lerp(1.30f, 1.72f, climax);
            starBright     = lerp(baseGlow, 1.0f, settle);
            heavensBoost   = climax * (1.0f - smooth01(m_story.outroPos + 6.0f, m_totalTextAdvance - 18.0f, adv));

            // Dramatic unmistakable "one final twinkle down to Emil"!
            if (adv >= m_story.twinklePos - 3.0f && adv <= m_story.twinklePos + 16.0f) {
                float tu = (adv - (m_story.twinklePos - 3.0f)) / 19.0f;
                float env = std::sin(std::clamp(tu, 0.0f, 1.0f) * PI);
                float pulse = 0.72f + 0.28f * std::sin(tu * TWO_PI * 2.5f);
                twinkleBoost = env * env * pulse * 1.45f;
                starBright  += twinkleBoost * 0.28f;
            }
        }
    }

    out.uniforms.starInfo  = {starBright, starOffX, starOffY, twinkleBoost};
    out.uniforms.starExtra = {streakLen, streakDirX, streakDirY, heavensBoost};

    // ========================================================================
    //  Festive Lighting Rig (Warm Gold Key + Beat-Twinkling Fairy Glow + Goa Accents!)
    // ========================================================================
    float carouselAngle = 0.88f + carouselClock * 0.42f;
    Mat4 carouselRot = Mat4::rotateY(-carouselAngle);
    Mat4 carouselWorld = Mat4::translate({0.0f, 0.18f, 0.0f}) * carouselRot;

    // Light 0: Warm Golden-Amber Key Light (illuminates carousel, cobblestone square & timber houses!)
    out.uniforms.lightPos[0]   = { 5.2f,  6.2f,  6.8f, 2.35f + 0.35f * beat * goa};
    out.uniforms.lightColor[0] = { 1.00f, 0.80f, 0.50f, 34.0f};

    // Light 1: Cool Winter Moonlight Rim -> vibrant Goa cyan-magenta shimmer in Phase 1!
    Vec3 moonCol = {0.56f, 0.78f, 1.00f};
    Vec3 goaRim  = {0.42f + 0.48f * (0.5f + 0.5f * std::sin(time * 2.1f)),
                    0.55f + 0.35f * (0.5f + 0.5f * std::cos(time * 1.6f)),
                    1.00f};
    Vec3 rimCol  = lerp(moonCol, goaRim, goa * 0.75f);
    out.uniforms.lightPos[1]   = {-6.8f,  5.6f, -4.5f, 1.95f + 0.55f * beat * goa};
    out.uniforms.lightColor[1] = {rimCol.x, rimCol.y, rimCol.z, 42.0f};

    // Light 2: Rich Warm Amber Carousel & Street Lantern Glow (casts cozy pool onto the square!)
    float twinkle = 1.0f + 0.14f * std::sin(time * 5.2f) + 0.07f * std::sin(time * 11.7f)
                  + beat * goa * 0.48f;
    out.uniforms.lightPos[2]   = { 0.0f,  1.25f,  0.0f, 2.15f * twinkle};
    out.uniforms.lightColor[2] = { 1.00f, 0.62f, 0.18f, 13.5f};

    // Light 3: Rudolph's glowing red nose / Goa accent pulse
    float rudolphAngle = 122.0f * PI / 180.0f;
    Vec3 rudolphLocal  = {std::cos(rudolphAngle) * 1.62f, 0.35f, std::sin(rudolphAngle) * 1.62f};
    Vec3 rudolphWorld  = carouselWorld.transformPoint(rudolphLocal);
    out.uniforms.lightPos[3]   = {rudolphWorld.x, rudolphWorld.y + 0.25f, rudolphWorld.z, 1.35f + 0.45f * beat * goa};
    out.uniforms.lightColor[3] = {1.00f, 0.20f, 0.16f, 6.8f};

    // ========================================================================
    //  0. Cozy Snow-Dusted Cobblestone Town Square, Sparse Wooden Houses & Fir Trees
    // ========================================================================
    {
        const float groundY = -1.24f; // Exact world Y of carousel plinth base (0.18 - 1.42)
        float lanternGlow = 0.95f + 0.10f * std::sin(time * 3.4f) + 0.25f * beat * goa;
        out.draws.push_back({MeshId::VillageSquare, Mat4::translate({0.0f, groundY, 0.0f}),
                             {lanternGlow, 0.0f, 0.0f, 0.0f}});

        // 3 sparsely spaced Nordic wooden houses framing the left & back of the square
        // (far-right opens up for the Hot Cocoa & Gingerbread stall!)
        struct HouseSpec {
            float x, z, scale;
            bool  isRed;
        };
        const HouseSpec houses[] = {
            {-7.6f, -2.6f, 0.96f, false}, // Warm timber chalet framing the left edge (with chimney smoke!)
            {-4.6f, -9.2f, 0.92f, true }, // Cozy Falu-red cottage set back on the left hill
            { 5.2f, -9.6f, 0.96f, false}, // Warm timber chalet set back on the right hill
        };
        for (size_t i = 0; i < 3; ++i) {
            const auto& h = houses[i];
            float y   = groundY + getVillageGroundY(h.x, h.z);
            float yaw = std::atan2(-h.x, 1.4f - h.z);
            Mat4 m = Mat4::translate({h.x, y, h.z}) * Mat4::rotateY(yaw) * Mat4::scale(h.scale);
            float winWarmth = 0.95f + 0.08f * std::sin(time * (2.1f + i * 0.7f));
            out.draws.push_back({h.isRed ? MeshId::WoodenHouseB : MeshId::WoodenHouseA, m,
                                 {winWarmth, 0.0f, 0.0f, 0.0f}});

            // Rising curling chimney smoke from the brown timber chalet on the left (i == 0)!
            if (i == 0) {
                Vec3 chimTop = m.transformPoint({1.25f * 0.45f, 1.62f + 1.05f + 0.45f, -0.98f * 0.28f});
                constexpr int PUFFS = 14;
                for (int p = 0; p < PUFFS; ++p) {
                    float age = std::fmod(time * 0.23f + static_cast<float>(p) / PUFFS, 1.0f);
                    float grow = std::clamp(age / 0.16f, 0.0f, 1.0f);
                    float fade = std::clamp((1.0f - age) / 0.30f, 0.0f, 1.0f);
                    float sc   = (0.11f + 0.28f * std::pow(age, 0.72f)) * grow * fade;
                    if (sc < 0.015f) continue;

                    float driftX = age * age * 1.15f + std::sin(age * 5.4f + p * 1.3f) * 0.14f * age;
                    float driftY = age * 2.55f;
                    float driftZ = -age * 0.38f + std::cos(age * 4.3f + p * 0.9f) * 0.11f * age;
                    Mat4 pm = Mat4::translate(chimTop + Vec3{driftX, driftY, driftZ})
                            * Mat4::rotateY(time * 0.45f + p * 0.8f)
                            * Mat4::rotateZ(age * 1.6f + p)
                            * Mat4::scale(sc);
                    out.draws.push_back({MeshId::SmokePuff, pm, {1.0f, 0.0f, 0.0f, 0.0f}});
                }
            }
        }

        // ====================================================================
        //  0a. EMIL DECORATING THE CHRISTMAS TREE BESIDE THE LEFT WOODEN HOUSE!
        // ====================================================================
        const Vec2 emilTreePos = {-6.05f, -4.65f};
        {
            float ty = groundY + getVillageGroundY(emilTreePos.x, emilTreePos.y);
            Mat4 treeXf = Mat4::translate({emilTreePos.x, ty, emilTreePos.y})
                        * Mat4::rotateY(0.52f)
                        * Mat4::scale(0.88f);
            float treeLights = 1.05f + 0.16f * std::sin(time * 4.2f) + 0.25f * beat * goa;
            out.draws.push_back({MeshId::EmilTree, treeXf, {treeLights, 0.0f, 0.0f, 0.0f}});

            // Emil stands on his wooden step-stool right beside the right side of his tree,
            // turned in an expressive 3/4 profile toward the boughs & camera as he hangs ornaments!
            const Vec2 emilPos = {-5.14f, -4.34f};
            float ey = groundY + getVillageGroundY(emilPos.x, emilPos.y);
            // Face the Christmas tree in a clear 3/4 side profile so his rosy face & raised arm shine!
            float baseYaw   = std::atan2(emilTreePos.x - emilPos.x, emilTreePos.y - emilPos.y) + 0.46f;
            float reachWave = std::sin(time * 1.95f);
            float reachUp   = (0.5f + 0.5f * reachWave) * (1.0f - starEventFocus);
            float emilYaw   = baseYaw + std::sin(time * 0.95f) * 0.14f * (1.0f - starEventFocus)
                            - starEventFocus * 0.72f; // turns gently toward the sky star during fall/rise!
            float emilPitch = -0.06f * reachUp - 0.22f * starEventFocus;
            float emilRoll  = std::sin(time * 1.95f + 0.4f) * 0.045f * (1.0f - starEventFocus);
            float emilBob   = 0.022f * reachUp + beat * goa * 0.02f;

            Mat4 emilXf = Mat4::translate({emilPos.x, ey + emilBob, emilPos.y})
                        * Mat4::rotateY(emilYaw)
                        * Mat4::rotateX(emilPitch)
                        * Mat4::rotateZ(emilRoll);
            out.draws.push_back({MeshId::EmilDecorating, emilXf, {1.05f, 0.0f, 0.0f, 0.0f}});
        }

        // Dense multi-layered Nordic Winter Pine Forest behind the houses + framing evergreens!
        // (Keeps house clearings, Emil's yard, and the bright upper-right Bethlehem Star cleanly framed!)
        struct TreeSpec {
            float x, z, scale, yaw;
        };
        const TreeSpec flankingTrees[] = {
            // Outer left & right village framing pines
            {-9.1f,  0.9f, 0.96f, 0.4f},
            {-10.7f, -1.9f, 1.15f, 1.5f},
            {-9.8f, -5.6f, 1.20f, 0.9f},
            { 8.8f,  0.9f, 0.95f, 2.9f},
            { 8.5f, -3.2f, 1.10f, 1.2f},
            { 9.9f, -5.6f, 1.18f, 0.2f},
            { 10.8f, -1.9f, 1.14f, 5.3f},
            { 7.2f, -6.5f, 1.02f, 3.8f},
        };
        for (const auto& t : flankingTrees) {
            float y = groundY + getVillageGroundY(t.x, t.z);
            Mat4 m = Mat4::translate({t.x, y, t.z})
                   * Mat4::rotateY(t.yaw)
                   * Mat4::scale({t.scale, t.scale * 1.06f, t.scale});
            out.draws.push_back({MeshId::PineTree, m, {1.0f, 0.0f, 0.0f, 0.0f}});
        }

        // Lush 3-layer dense pine forest stretching across the snowy hills behind all 3 wooden houses!
        struct ForestBand {
            float zBase;
            float xSpan;
            int   count;
            float scaleMin;
            float scaleMax;
            uint32_t seedBase;
        };
        const ForestBand forestBands[] = {
            // Front forest edge tucked closely behind the houses (no clipping into houses!)
            {-10.4f, 15.5f, 17, 0.96f, 1.22f, 4100u},
            // Dense middle forest wall filling all horizon gaps behind the village
            {-14.2f, 18.0f, 23, 1.05f, 1.38f, 6200u},
            // Deep back forest ridge rising along the snowy hills for authentic forest depth!
            {-18.6f, 21.0f, 26, 1.12f, 1.52f, 8300u},
        };
        for (const auto& band : forestBands) {
            for (int i = 0; i < band.count; ++i) {
                uint32_t s = band.seedBase + static_cast<uint32_t>(i) * 37u;
                float u  = (static_cast<float>(i) + 0.5f) / static_cast<float>(band.count);
                float fx = (-band.xSpan + u * 2.0f * band.xSpan) + (hashFloat(s + 1u) - 0.5f) * 1.45f;
                float fz = band.zBase + (hashFloat(s + 2u) - 0.5f) * 2.15f;

                // Ensure clean clearance from all 3 wooden houses & Emil's Christmas tree
                bool blocked = false;
                for (size_t hi = 0; hi < 3; ++hi) {
                    float dx = fx - houses[hi].x;
                    float dz = fz - houses[hi].z;
                    if (dx * dx + dz * dz < 2.65f * 2.65f) { blocked = true; break; }
                }
                if (blocked) continue;
                {
                    float dx = fx - emilTreePos.x;
                    float dz = fz - emilTreePos.y;
                    if (dx * dx + dz * dz < 2.35f * 2.35f) continue;
                }

                float sc = lerp(band.scaleMin, band.scaleMax, hashFloat(s + 3u));
                // Keep the back-right treeline slightly lower directly under the Star of Bethlehem
                if (fx > 3.5f && fx < 11.5f && fz < -12.0f) {
                    sc = std::min(sc, 1.18f);
                }
                float yaw = hashFloat(s + 4u) * TWO_PI;
                float fy  = groundY + getVillageGroundY(fx, fz);
                Mat4 m = Mat4::translate({fx, fy, fz})
                       * Mat4::rotateY(yaw)
                       * Mat4::scale({sc, sc * (1.02f + 0.14f * hashFloat(s + 5u)), sc});
                out.draws.push_back({MeshId::PineTree, m, {1.0f, 0.0f, 0.0f, 0.0f}});
            }
        }

        // Tiny glowing fallen star peeking from the snowy forest edge behind Emil's house while missing from the sky!
        if (littleStarGlow > 0.02f) {
            Vec3 driftPos = {-5.75f, groundY + getVillageGroundY(-5.75f, -7.8f) + 0.42f, -7.8f};
            float pulse = 0.85f + 0.15f * std::sin(time * (littleStarGlow < 0.45f ? 8.0f : 4.2f));
            float sc = 0.36f + 0.22f * littleStarGlow;
            Mat4 sMat = Mat4::translate(driftPos) * Mat4::rotateY(time * 1.4f) * Mat4::scale(sc);
            out.draws.push_back({MeshId::CarouselStar, sMat, {littleStarGlow * 1.65f * pulse, 0.0f, 1.0f, 0.0f}});
            Mat4 spkMat = Mat4::translate(driftPos) * Mat4::rotateZ(time * 0.9f) * Mat4::scale(0.18f + 0.24f * littleStarGlow);
            out.draws.push_back({MeshId::StarSparkle, spkMat, {littleStarGlow * 1.45f * pulse, 0.0f, 1.0f, 0.0f}});
        }

        // ====================================================================
        //  0b. Cozy Hot Cocoa & Gingerbread Market Stall + Villagers on the Square!
        // ====================================================================
        auto emitCocoaSteam = [&](const Vec3& origin, int count, float heightSpan, float baseScale, float phaseOff) {
            for (int p = 0; p < count; ++p) {
                float age  = std::fmod(time * 0.58f + phaseOff + static_cast<float>(p) / count, 1.0f);
                float grow = std::clamp(age / 0.18f, 0.0f, 1.0f);
                float fade = std::clamp((1.0f - age) / 0.32f, 0.0f, 1.0f);
                float sc   = (baseScale * (0.55f + 0.95f * age)) * grow * fade;
                if (sc < 0.008f) continue;

                float dx = std::sin(age * 6.5f + p * 1.7f + phaseOff * 4.0f) * 0.032f * age + age * 0.045f;
                float dy = age * heightSpan;
                float dz = std::cos(age * 5.2f + p * 1.3f) * 0.025f * age;
                Mat4 sm = Mat4::translate(origin + Vec3{dx, dy, dz})
                        * Mat4::rotateY(time * 0.9f + p * 1.1f)
                        * Mat4::scale(sc);
                out.draws.push_back({MeshId::SteamPuff, sm, {1.15f, 0.0f, 0.0f, 0.0f}});
            }
        };

        // Cozy Christmas Market Stall serving Hot Cocoa & Gingerbread aligned neatly along the curved curb!
        {
            float stallAng = -22.0f * PI / 180.0f;
            float stallR   = 5.68f; // Sits just outside the r=5.00 granite curb with zero tile overlap!
            float sx = std::cos(stallAng) * stallR;
            float sz = std::sin(stallAng) * stallR;
            float sy = groundY + getVillageGroundY(sx, sz);
            // Facing directly toward the square center makes the counter perfectly tangent to the round curb
            float stallYaw = std::atan2(-sx, -sz);
            Mat4 stallXf = Mat4::translate({sx, sy, sz}) * Mat4::rotateY(stallYaw);
            out.draws.push_back({MeshId::CocoaStall, stallXf, {lanternGlow, 0.0f, 0.0f, 0.0f}});

            // Rising hot steam from the copper cocoa kettle & counter mugs!
            Vec3 kettleTop = stallXf.transformPoint({-0.46f, 1.19f, 0.20f});
            Vec3 counterMug = stallXf.transformPoint({-0.01f, 0.97f, 0.40f});
            emitCocoaSteam(kettleTop,  7, 0.48f, 0.068f, 0.00f);
            emitCocoaSteam(counterMug, 5, 0.32f, 0.046f, 0.37f);
        }

        const float playClock = time + goaAccum * 0.45f;

        // 1) Two Adults sitting cozily together on the front-right wooden bench drinking steaming hot cocoa!
        {
            float aR = 30.0f * PI / 180.0f;
            float bx = std::cos(aR) * 4.20f;
            float bz = std::sin(aR) * 4.20f;
            float yawR = std::atan2(-bx * 0.72f, 2.20f - bz);
            Mat4 benchXf = Mat4::translate({bx, groundY, bz}) * Mat4::rotateY(yawR);

            float swayA = std::sin(time * 1.8f) * 0.028f + beat * goa * 0.04f;
            float swayB = std::sin(time * 1.8f + 1.1f) * 0.028f + beat * goa * 0.04f;
            Mat4 seatA = benchXf * Mat4::translate({-0.28f, 0.0f, 0.03f})
                       * Mat4::rotateY(0.12f) * Mat4::rotateZ(swayA);
            Mat4 seatB = benchXf * Mat4::translate({ 0.28f, 0.0f, 0.03f})
                       * Mat4::rotateY(-0.14f) * Mat4::rotateZ(-swayB);
            out.draws.push_back({MeshId::AdultSeatedA, seatA, {1.0f, 0.0f, 0.0f, 0.0f}});
            out.draws.push_back({MeshId::AdultSeatedB, seatB, {1.0f, 0.0f, 0.0f, 0.0f}});

            // Rising wisps of hot steam from BOTH piping hot cocoa mugs!
            Vec3 mugTopA = seatA.transformPoint({0.02f, 0.89f, 0.175f});
            Vec3 mugTopB = seatB.transformPoint({0.00f, 0.81f, 0.195f});
            emitCocoaSteam(mugTopA, 6, 0.38f, 0.052f, 0.15f);
            emitCocoaSteam(mugTopB, 6, 0.38f, 0.052f, 0.62f);
        }

        // 2) Two Strolling Adults walking leisurely around the cobblestone square
        {
            // Adult A: leisurely stroll along left/back-left side of square
            float phaseA = time * 0.24f;
            float angA   = (176.0f + 24.0f * std::sin(phaseA)) * PI / 180.0f;
            float velA   = std::cos(phaseA);
            float radA   = 3.80f;
            float ax     = std::cos(angA) * radA;
            float az     = std::sin(angA) * radA;
            // Face walking direction when moving, turn gently toward carousel when pausing at ends
            float tangentYawA = std::atan2(-std::sin(angA) * (velA >= 0.0f ? 1.0f : -1.0f),
                                            std::cos(angA) * (velA >= 0.0f ? 1.0f : -1.0f));
            float speedFracA  = std::min(1.0f, std::fabs(velA) * 2.2f);
            float bobA        = std::fabs(std::sin(time * 5.2f)) * 0.028f * speedFracA + beat * goa * 0.025f;
            float rollA       = std::sin(time * 5.2f) * 0.045f * speedFracA;
            Mat4 mA = Mat4::translate({ax, groundY + bobA, az})
                    * Mat4::rotateY(tangentYawA)
                    * Mat4::rotateZ(rollA);
            out.draws.push_back({MeshId::AdultCoatA, mA, {1.0f, 0.0f, 0.0f, 0.0f}});

            // Adult B: leisurely stroll along right/back-right side of square
            float phaseB = time * 0.21f + 1.7f;
            float angB   = (-34.0f + 20.0f * std::sin(phaseB)) * PI / 180.0f;
            float velB   = std::cos(phaseB);
            float radB   = 3.76f;
            float bx     = std::cos(angB) * radB;
            float bz     = std::sin(angB) * radB;
            float tangentYawB = std::atan2(-std::sin(angB) * (velB >= 0.0f ? 1.0f : -1.0f),
                                            std::cos(angB) * (velB >= 0.0f ? 1.0f : -1.0f));
            float speedFracB  = std::min(1.0f, std::fabs(velB) * 2.2f);
            float bobB        = std::fabs(std::sin(time * 4.8f + 0.8f)) * 0.028f * speedFracB + beat * goa * 0.025f;
            float rollB       = std::sin(time * 4.8f + 0.8f) * 0.045f * speedFracB;
            Mat4 mB = Mat4::translate({bx, groundY + bobB, bz})
                    * Mat4::rotateY(tangentYawB)
                    * Mat4::rotateZ(rollB);
            out.draws.push_back({MeshId::AdultCoatB, mB, {1.0f, 0.0f, 0.0f, 0.0f}});
        }

        // 3) Three Playful Children walking around & throwing snowballs at each other!
        {
            auto evalChildPos = [](int idx, float t) -> Vec2 {
                if (idx == 0) {
                    // Child 0 (Blue): playful zone on front-left of square
                    return {-3.15f + 0.55f * std::sin(t * 0.52f),
                             2.05f + 0.52f * std::cos(t * 0.39f)};
                } else if (idx == 1) {
                    // Child 1 (Green): playful zone right in front of the carousel
                    return {-0.30f + 0.92f * std::sin(t * 0.44f + 0.8f),
                             3.02f + 0.16f * std::cos(t * 0.88f)};
                } else {
                    // Child 2 (Berry): playful zone on front-right between carousel & bench
                    return { 2.22f + 0.42f * std::sin(t * 0.48f + 2.1f),
                             2.42f + 0.36f * std::cos(t * 0.37f + 0.5f)};
                }
            };

            constexpr float ROUND_DUR   = 2.15f;
            constexpr float T_WINDUP    = 0.16f;
            constexpr float T_LAUNCH    = 0.56f;
            constexpr float FLIGHT_DUR  = 0.82f;
            constexpr float T_IMPACT    = T_LAUNCH + FLIGHT_DUR;
            constexpr float SPLASH_DUR  = 0.50f;

            const int pairs[6][2] = {{0, 1}, {1, 2}, {2, 0}, {1, 0}, {2, 1}, {0, 2}};
            int   roundIdx = static_cast<int>(std::floor(playClock / ROUND_DUR));
            float lt       = playClock - static_cast<float>(roundIdx) * ROUND_DUR;
            int   thrower  = pairs[roundIdx % 6][0];
            int   target   = pairs[roundIdx % 6][1];

            // Compute each child's position & walking velocity
            Vec2 childPos[3];
            Vec2 childVel[3];
            for (int c = 0; c < 3; ++c) {
                childPos[c] = evalChildPos(c, playClock);
                Vec2 nextP  = evalChildPos(c, playClock + 0.05f);
                childVel[c] = (nextP - childPos[c]) * 20.0f;
            }

            const MeshId childMeshes[3] = {MeshId::ChildBlue, MeshId::ChildGreen, MeshId::ChildBerry};
            Mat4 throwerHandXf = Mat4::identity();

            for (int c = 0; c < 3; ++c) {
                float cx = childPos[c].x;
                float cz = childPos[c].y;
                float cy = groundY + getVillageGroundY(cx, cz);

                // Default facing along walking direction
                float walkYaw = std::atan2(childVel[c].x, childVel[c].y);
                float yaw     = walkYaw;
                float pitch   = 0.0f;
                float roll    = std::sin(playClock * 7.8f + c * 2.1f) * 0.075f;
                float hopY    = std::fabs(std::sin(playClock * 7.8f + c * 2.1f)) * 0.036f;

                if (c == thrower && lt < T_LAUNCH + 0.35f) {
                    // Turn toward target & perform expressive wind-up -> throw lunge!
                    Vec2 toTgt = childPos[target] - childPos[c];
                    yaw = std::atan2(toTgt.x, toTgt.y);
                    if (lt < T_LAUNCH) {
                        float w = std::clamp((lt - T_WINDUP) / (T_LAUNCH - T_WINDUP), 0.0f, 1.0f);
                        pitch = -0.22f * w;
                        yaw  -= 0.32f * w;
                        roll  = 0.0f;
                        hopY  = 0.01f * w;
                    } else {
                        float f = std::clamp((lt - T_LAUNCH) / 0.25f, 0.0f, 1.0f);
                        float ease = std::sin(f * PI);
                        pitch = 0.28f * ease;
                        yaw  += 0.28f * ease;
                        roll  = 0.0f;
                        hopY  = 0.05f * ease;
                    }
                } else if (c == target && lt >= T_IMPACT - 0.12f && lt < T_IMPACT + 0.45f) {
                    // Cute dodge-hop & turn toward thrower when snowball lands!
                    Vec2 toThr = childPos[thrower] - childPos[c];
                    yaw = std::atan2(toThr.x, toThr.y);
                    float d = std::clamp((lt - (T_IMPACT - 0.12f)) / 0.57f, 0.0f, 1.0f);
                    hopY  = std::sin(d * PI) * 0.14f;
                    roll  = std::sin(d * TWO_PI) * 0.16f;
                }

                Mat4 cm = Mat4::translate({cx, cy + hopY + beat * goa * 0.03f, cz})
                        * Mat4::rotateY(yaw)
                        * Mat4::rotateX(pitch)
                        * Mat4::rotateZ(roll);
                out.draws.push_back({childMeshes[c], cm, {1.0f, 0.0f, 0.0f, 0.0f}});

                if (c == thrower) {
                    throwerHandXf = cm;
                }
            }

            // Snowball lifecycle: held in hand during wind-up -> crisp arcing throw + snow trail -> splash!
            if (lt >= T_WINDUP && lt < T_LAUNCH) {
                Vec3 handPos = throwerHandXf.transformPoint({0.155f, 0.61f, 0.19f});
                out.draws.push_back({MeshId::Snowball, Mat4::translate(handPos) * Mat4::scale(1.30f),
                                     {1.25f, 0.0f, 0.0f, 0.0f}});
            } else if (lt >= T_LAUNCH && lt < T_IMPACT) {
                float tLaunchClock = static_cast<float>(roundIdx) * ROUND_DUR + T_LAUNCH;
                float tImpactClock = static_cast<float>(roundIdx) * ROUND_DUR + T_IMPACT;
                Vec2 pStart2 = evalChildPos(thrower, tLaunchClock);
                Vec2 pEnd2   = evalChildPos(target,  tImpactClock);
                Vec3 pStart  = {pStart2.x, groundY + getVillageGroundY(pStart2.x, pStart2.y) + 0.58f, pStart2.y};
                Vec3 pEnd    = {pEnd2.x,   groundY + getVillageGroundY(pEnd2.x,   pEnd2.y)   + 0.44f, pEnd2.y};

                float u    = (lt - T_LAUNCH) / FLIGHT_DUR;
                float dist = length(pEnd - pStart);
                float arcH = 0.34f + dist * 0.11f; // snappy, super-readable arc across the square!

                // Main snowball + 3 trailing tiny snow flecks so the throw trajectory is crystal clear!
                for (int tr = 0; tr < 4; ++tr) {
                    float tu = u - tr * 0.045f;
                    if (tu < 0.0f) continue;
                    Vec3 sp = lerp(pStart, pEnd, tu);
                    sp.y   += 4.0f * arcH * tu * (1.0f - tu);
                    float sc = (tr == 0) ? 1.48f : (0.72f - tr * 0.16f);
                    out.draws.push_back({MeshId::Snowball, Mat4::translate(sp) * Mat4::scale(sc),
                                         {1.30f, 0.0f, 0.0f, 0.0f}});
                }
            } else if (lt >= T_IMPACT && lt < T_IMPACT + SPLASH_DUR) {
                // Playful 6-puff snowball splash burst!
                float tImpactClock = static_cast<float>(roundIdx) * ROUND_DUR + T_IMPACT;
                Vec2 pEnd2 = evalChildPos(target, tImpactClock);
                Vec3 hit   = {pEnd2.x, groundY + getVillageGroundY(pEnd2.x, pEnd2.y) + 0.44f, pEnd2.y};
                float su   = (lt - T_IMPACT) / SPLASH_DUR;
                float sc   = (1.0f - su) * 0.82f;
                for (int k = 0; k < 6; ++k) {
                    float a = k * (TWO_PI / 6.0f) + roundIdx * 0.7f;
                    Vec3 dir = {std::cos(a) * 0.46f, 0.36f + 0.18f * (k % 2), std::sin(a) * 0.46f};
                    Vec3 sp  = hit + dir * su + Vec3{0.0f, -0.78f * su * su, 0.0f};
                    out.draws.push_back({MeshId::Snowball, Mat4::translate(sp) * Mat4::scale(sc),
                                         {1.30f, 0.0f, 0.0f, 0.0f}});
                }
            }
        }
    }

    // ========================================================================
    //  1. Golden Carousel Structure (base, poles, canopy, fairy lights, gifts, mini tree)
    // ========================================================================
    float fairyBoost = 1.0f + 0.12f * std::sin(time * 4.5f) + beat * goa * 0.38f;
    out.draws.push_back({MeshId::CarouselBase, carouselWorld, {fairyBoost, 0.0f, 0.0f, 0.0f}});

    // ========================================================================
    //  1b. CLASSIC 5-POINT 3D GOLDEN STAR ATOP THE CAROUSEL
    // ========================================================================
    {
        float starTwinkle = 0.5f
            + 0.30f * std::sin(time * 3.8f)
            + 0.20f * std::sin(time * 8.5f + 0.8f);
        starTwinkle = std::clamp(starTwinkle, 0.0f, 1.0f);

        float starScale = 1.0f + 0.03f * starTwinkle + 0.05f * beat * goa;
        float starSpin  = time * 0.75f + goaAccum * 1.45f;
        Mat4 starModel  = Mat4::translate({0.0f, 0.18f + 3.17f, 0.0f})
                        * Mat4::rotateY(starSpin)
                        * Mat4::scale(starScale);
        // Keep vParams.z = 0 so the star uses rich metallic 24k gold PBR shading instead of white blowout
        float starGlow  = 0.85f + 0.45f * starTwinkle + 0.35f * beat * goa;
        out.draws.push_back({MeshId::CarouselStar, starModel, {starGlow, 0.0f, 0.0f, 0.0f}});
    }

    // ========================================================================
    //  2. Santa Claus in his Crimson & Gold Sleigh on the carousel deck
    // ========================================================================
    {
        float sleighTheta = 0.0f;
        float sleighR     = 1.54f;
        float sleighBob   = std::sin(carouselClock * 2.4f) * (0.035f + 0.035f * goa) + beat * goa * 0.04f;
        float sleighPitch = std::cos(carouselClock * 2.4f) * (0.03f + 0.03f * goa);
        Mat4 local = Mat4::translate({std::cos(sleighTheta) * sleighR, -0.94f + sleighBob, std::sin(sleighTheta) * sleighR})
                   * Mat4::rotateY(-sleighTheta)
                   * Mat4::rotateX(sleighPitch);
        out.draws.push_back({MeshId::SantaSleigh, carouselWorld * local, {1.0f, 0.0f, 0.0f, 0.0f}});
    }

    // ========================================================================
    //  3. Three Prancing Carousel Reindeer (including Rudolph leading the team!)
    // ========================================================================
    struct DeerSlot {
        float  angleDeg;
        float  radius;
        float  phase;
        MeshId mesh;
    };
    const DeerSlot deerSlots[3] = {
        { 46.0f, 1.66f, 0.0f, MeshId::Reindeer},
        { 84.0f, 1.44f, 2.1f, MeshId::Reindeer},
        {122.0f, 1.62f, 4.2f, MeshId::ReindeerRudolph},
    };
    for (const auto& d : deerSlots) {
        float th    = d.angleDeg * PI / 180.0f;
        float bob   = std::sin(carouselClock * 2.8f + d.phase) * (0.14f + 0.06f * goa)
                    + beat * goa * 0.06f;
        float pitch = -0.06f + std::cos(carouselClock * 2.8f + d.phase) * (0.07f + 0.05f * goa);
        Mat4 local  = Mat4::translate({std::cos(th) * d.radius, -0.72f + bob, std::sin(th) * d.radius})
                    * Mat4::rotateY(-th)
                    * Mat4::rotateX(pitch);
        float noseBoost = (d.mesh == MeshId::ReindeerRudolph) ? (1.0f + 0.55f * beat * goa) : 1.0f;
        out.draws.push_back({d.mesh, carouselWorld * local, {noseBoost, 0.0f, 0.0f, 0.0f}});
    }

    // ========================================================================
    //  4. Falling 3D Crystalline Snowflakes (Hero close-ups + winter depth snowfall)
    // ========================================================================
    for (const auto& f : m_flakes) {
        float yRange = f.isHero ? 6.8f : 10.6f;
        float yTop   = f.isHero ? 3.5f : 5.4f;
        float rawY   = f.baseY - snowClock * f.fallSpeed;
        float wrapped = std::fmod(yTop - rawY, yRange);
        if (wrapped < 0.0f) wrapped += yRange;
        float y = yTop - wrapped;

        float x = f.baseX + std::sin(snowClock * f.swayFreq + f.phase) * (f.swayAmp * (1.0f + 0.45f * goa));
        float z = f.z + std::cos(snowClock * f.swayFreq * 0.7f + f.phase) * (f.swayAmp * 0.35f);

        float rx, ry, rz;
        if (f.isHero) {
            rx = std::sin(snowClock * f.rotSpeedX + f.phase) * 0.52f;
            ry = std::cos(snowClock * f.rotSpeedY + f.phase) * 0.60f;
            rz = snowClock * f.rotSpeedZ + f.phase;
        } else {
            rx = snowClock * f.rotSpeedX + f.phase;
            ry = snowClock * f.rotSpeedY + f.phase * 1.3f;
            rz = snowClock * f.rotSpeedZ;
        }

        Mat4 model = Mat4::translate({x, y, z})
                   * Mat4::rotateZ(rz)
                   * Mat4::rotateY(ry)
                   * Mat4::rotateX(rx)
                   * Mat4::scale(f.scale);

        MeshId mid = static_cast<MeshId>(static_cast<uint32_t>(MeshId::Snowflake0) + f.variant);
        float glint = (f.isHero ? 1.35f : 1.0f) + 0.30f * beat * goa;
        out.draws.push_back({mid, model, {glint, 1.0f, 0.0f, 0.0f}});
    }

    // ========================================================================
    //  5. Bottom Snow-Capped Demoscene Scroller (NDC coords: X[-1..1], Y[-1..1])
    // ========================================================================
    if (m_font && !m_glyphIndices.empty()) {
        // Frosted festive dark-navy translucent bar along bottom edge (NDC y = -1.0 .. -0.71)
        const float barTopY = -0.70f;
        const float barBotY = -1.00f;
        pushQuad2D(out.scrollerBgVerts, -1.0f, barBotY, 1.0f, barTopY,
                   0.0f, 0.0f, 0.0f, 0.0f,
                   {0.03f, 0.07f, 0.16f, 0.58f},
                   {0.02f, 0.04f, 0.11f, 0.86f});
        // Gleaming golden top & bottom divider lines framing the scroller ribbon!
        pushQuad2D(out.scrollerBgVerts, -1.0f, barTopY - 0.008f, 1.0f, barTopY + 0.004f,
                   0.0f, 0.0f, 0.0f, 0.0f,
                   {1.00f, 0.84f, 0.34f, 0.92f},
                   {0.82f, 0.54f, 0.12f, 0.85f});
        pushQuad2D(out.scrollerBgVerts, -1.0f, barBotY + 0.004f, 1.0f, barBotY + 0.014f,
                   0.0f, 0.0f, 0.0f, 0.0f,
                   {0.82f, 0.54f, 0.12f, 0.75f},
                   {1.00f, 0.84f, 0.34f, 0.88f});

        float glyphH_px = static_cast<float>(height) * 0.145f;
        float glyphW_px = glyphH_px * (static_cast<float>(m_font->cellW) / static_cast<float>(m_font->cellH));

        float glyphW_ndc = (glyphW_px / static_cast<float>(width)) * 2.0f;
        float glyphH_ndc = (glyphH_px / static_cast<float>(height)) * 2.0f;

        float totalTextW_ndc = m_totalTextAdvance * glyphW_ndc;
        float speedNdc = (SCROLLER_SPEED * (static_cast<float>(height) / 720.0f) / static_cast<float>(width)) * 2.0f;

        float scrollOffset = std::fmod(scrollClock * speedNdc + 0.55f, std::max(totalTextW_ndc, 0.001f));
        float baseCenterY = -0.855f;

        // Render across enough wrap copies to always span NDC [-1.15 .. +1.15]
        int minCopy = static_cast<int>(std::floor((scrollOffset - 1.15f) / totalTextW_ndc));
        int maxCopy = static_cast<int>(std::ceil((scrollOffset + 1.15f) / totalTextW_ndc));

        for (int copy = minCopy; copy <= maxCopy; ++copy) {
            float copyBaseX = static_cast<float>(copy) * totalTextW_ndc - scrollOffset;
            for (size_t idx = 0; idx < m_glyphIndices.size(); ++idx) {
                int glyph = m_glyphIndices[idx];
                if (glyph == 0) continue;

                float xCenter = copyBaseX + m_glyphOffsets[idx] * glyphW_ndc;
                float xLeft   = xCenter - glyphW_ndc * 0.5f;
                if (xLeft + glyphW_ndc < -1.06f || xLeft > 1.06f) continue;

                float waveAmp = 0.022f + 0.012f * goa;
                float wave = std::sin(xCenter * 3.4f - scrollClock * 3.6f) * waveAmp
                           + std::sin(xCenter * 7.2f + scrollClock * 2.2f) * (0.007f + 0.005f * goa);
                float yBot = baseCenterY - glyphH_ndc * 0.5f + wave;
                float yTop = yBot + glyphH_ndc;

                float edgeAlpha = std::clamp((1.02f - std::fabs(xCenter)) * 6.0f, 0.0f, 1.0f);

                auto uv = m_font->getGlyphUV(glyph);
                Vec4 tint = {1.0f, 1.0f, 1.0f, edgeAlpha};
                pushQuad2D(out.scrollerTextVerts, xLeft, yBot, xLeft + glyphW_ndc, yTop,
                           uv.u0, uv.v0, uv.u1, uv.v1, tint, tint);
            }
        }
    }
}

} // namespace xmas
