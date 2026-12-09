#pragma once

#include "math.hpp"
#include "mesh.hpp"
#include "geometry.hpp"
#include "font.hpp"
#include <vector>
#include <string>
#include <cstdint>

namespace xmas {

// Identical memory layout in C++, GLSL (std140), and HLSL (cbuffer)
struct alignas(16) FrameUniforms {
    Mat4 viewProj;
    Vec4 cameraPos;      // xyz = eye, w = time
    Vec4 screenInfo;     // x = width, y = height, z = aspect, w = goaEnergy
    Vec4 lightPos[4];    // xyz = world position, w = intensity
    Vec4 lightColor[4];  // rgb = color, w = radius
    Vec4 starInfo;       // x = brightness (0=gone, 1=normal, 2=radiant), y = posOffX, z = posOffY, w = twinkleBoost
    Vec4 starExtra;      // x = streakTailLen, y = streakDirX, z = streakDirY, w = heavensBoost
};
static_assert(sizeof(FrameUniforms) == 64 + 16 + 16 + 64 + 64 + 16 + 16, "FrameUniforms layout mismatch");

struct DrawItem {
    MeshId mesh;
    Mat4   model;
    Vec4   params; // x = sparkle/emissive boost, y = isSnowflake (1.0 or 0.0), z/w = extra
};

struct FrameData {
    FrameUniforms         uniforms;
    std::vector<DrawItem> draws;
    std::vector<Vertex2D> scrollerBgVerts;   // solid untextured gradient bar (white pixel UV or alpha tint)
    std::vector<Vertex2D> scrollerTextVerts; // textured snowy font quads
};

class DemoScene {
public:
    DemoScene();

    void init(const FontAtlas& font, const std::string& scrollerTextUtf8);
    void buildFrame(double timeSeconds, uint32_t width, uint32_t height, FrameData& outFrame) const;

private:
    struct SnowflakeInstance {
        uint8_t variant;
        float   baseX;
        float   baseY;
        float   z;
        float   scale;
        float   fallSpeed;
        float   swayAmp;
        float   swayFreq;
        float   phase;
        float   rotSpeedX;
        float   rotSpeedY;
        float   rotSpeedZ;
        bool    isHero;
    };

    struct StarStoryBeats {
        bool  valid       = false;
        float dimStart    = 0.0f;
        float dimEnd      = 0.0f;
        float fallStart   = 0.0f;
        float fallEnd     = 0.0f;
        float foundPos    = 0.0f;
        float help1Pos    = 0.0f;
        float help2Pos    = 0.0f;
        float help3Pos    = 0.0f;
        float riseStart   = 0.0f;
        float riseEnd     = 0.0f;
        float brighterPos = 0.0f;
        float twinklePos  = 0.0f;
        float outroPos    = 0.0f;
    };

    const FontAtlas* m_font = nullptr;
    std::vector<int> m_glyphIndices;
    std::vector<float> m_glyphOffsets;   // Proportional X center offsets in cellW units
    float m_totalTextAdvance = 1.0f;
    StarStoryBeats m_story;
    std::vector<SnowflakeInstance> m_flakes;
};

} // namespace xmas
