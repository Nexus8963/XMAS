#pragma once

#include "math.hpp"
#include <vector>
#include <cstdint>

namespace xmas {

struct Material {
    Vec3  color     = {1.0f, 1.0f, 1.0f};
    float metallic  = 0.0f;
    float roughness = 0.5f;
    float emissive  = 0.0f;
};

struct Vertex3D {
    float pos[3];
    float normal[3];
    float color[3];
    float mat[3]; // metallic, roughness, emissive
};
static_assert(sizeof(Vertex3D) == 48, "Vertex3D must be tightly packed 48 bytes");

struct Vertex2D {
    float pos[2];   // NDC [-1, 1]
    float uv[2];    // [0, 1]
    float color[4]; // RGBA tint
};
static_assert(sizeof(Vertex2D) == 32, "Vertex2D must be tightly packed 32 bytes");

struct MeshData {
    std::vector<Vertex3D> vertices;
    std::vector<uint32_t> indices;

    void clear() {
        vertices.clear();
        indices.clear();
    }
};

class MeshBuilder {
public:
    MeshData data;

    uint32_t addVertex(const Vec3& p, const Vec3& n, const Material& m) {
        uint32_t idx = static_cast<uint32_t>(data.vertices.size());
        Vertex3D v{};
        v.pos[0] = p.x; v.pos[1] = p.y; v.pos[2] = p.z;
        Vec3 nn = normalize(n);
        v.normal[0] = nn.x; v.normal[1] = nn.y; v.normal[2] = nn.z;
        v.color[0] = m.color.x; v.color[1] = m.color.y; v.color[2] = m.color.z;
        v.mat[0] = m.metallic; v.mat[1] = m.roughness; v.mat[2] = m.emissive;
        data.vertices.push_back(v);
        return idx;
    }

    void addTri(uint32_t a, uint32_t b, uint32_t c) {
        data.indices.push_back(a);
        data.indices.push_back(b);
        data.indices.push_back(c);
    }

    void addFlatTri(const Vec3& a, const Vec3& b, const Vec3& c, const Material& m) {
        Vec3 n = normalize(cross(b - a, c - a));
        uint32_t ia = addVertex(a, n, m);
        uint32_t ib = addVertex(b, n, m);
        uint32_t ic = addVertex(c, n, m);
        addTri(ia, ib, ic);
    }

    void addFlatQuad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, const Material& m) {
        Vec3 n = normalize(cross(b - a, c - a));
        uint32_t ia = addVertex(a, n, m);
        uint32_t ib = addVertex(b, n, m);
        uint32_t ic = addVertex(c, n, m);
        uint32_t id = addVertex(d, n, m);
        addTri(ia, ib, ic);
        addTri(ia, ic, id);
    }

    // Append transformed copy of another MeshData
    void appendTransformed(const MeshData& src, const Mat4& xform) {
        uint32_t base = static_cast<uint32_t>(data.vertices.size());
        data.vertices.reserve(data.vertices.size() + src.vertices.size());
        data.indices.reserve(data.indices.size() + src.indices.size());
        for (const auto& v : src.vertices) {
            Vertex3D out = v;
            Vec3 p = xform.transformPoint({v.pos[0], v.pos[1], v.pos[2]});
            Vec3 n = normalize(xform.transformDir({v.normal[0], v.normal[1], v.normal[2]}));
            out.pos[0] = p.x; out.pos[1] = p.y; out.pos[2] = p.z;
            out.normal[0] = n.x; out.normal[1] = n.y; out.normal[2] = n.z;
            data.vertices.push_back(out);
        }
        for (uint32_t idx : src.indices) {
            data.indices.push_back(base + idx);
        }
    }

    // Axis-aligned box transformed by xform
    void addBox(const Vec3& halfSize, const Mat4& xform, const Material& m) {
        const float x = halfSize.x, y = halfSize.y, z = halfSize.z;
        struct Face { Vec3 a, b, c, d; };
        const Face faces[6] = {
            {{-x,-y, z}, { x,-y, z}, { x, y, z}, {-x, y, z}}, // +Z
            {{ x,-y,-z}, {-x,-y,-z}, {-x, y,-z}, { x, y,-z}}, // -Z
            {{ x,-y, z}, { x,-y,-z}, { x, y,-z}, { x, y, z}}, // +X
            {{-x,-y,-z}, {-x,-y, z}, {-x, y, z}, {-x, y,-z}}, // -X
            {{-x, y, z}, { x, y, z}, { x, y,-z}, {-x, y,-z}}, // +Y
            {{-x,-y,-z}, { x,-y,-z}, { x,-y, z}, {-x,-y, z}}, // -Y
        };
        for (const auto& f : faces) {
            addFlatQuad(
                xform.transformPoint(f.a),
                xform.transformPoint(f.b),
                xform.transformPoint(f.c),
                xform.transformPoint(f.d),
                m
            );
        }
    }

    // Smooth UV sphere/ellipsoid
    void addEllipsoid(const Vec3& radii, const Mat4& xform, int slices, int stacks, const Material& m) {
        uint32_t base = static_cast<uint32_t>(data.vertices.size());
        for (int j = 0; j <= stacks; ++j) {
            float v = static_cast<float>(j) / stacks;
            float phi = v * PI;
            float sp = std::sin(phi), cp = std::cos(phi);
            for (int i = 0; i <= slices; ++i) {
                float u = static_cast<float>(i) / slices;
                float theta = u * TWO_PI;
                float ct = std::cos(theta), st = std::sin(theta);
                Vec3 localPos = {radii.x * sp * ct, radii.y * cp, radii.z * sp * st};
                Vec3 localNorm = {sp * ct / std::max(radii.x, 1e-4f),
                                  cp / std::max(radii.y, 1e-4f),
                                  sp * st / std::max(radii.z, 1e-4f)};
                addVertex(xform.transformPoint(localPos), xform.transformDir(localNorm), m);
            }
        }
        int stride = slices + 1;
        for (int j = 0; j < stacks; ++j) {
            for (int i = 0; i < slices; ++i) {
                uint32_t a = base + j * stride + i;
                uint32_t b = a + 1;
                uint32_t c = a + stride;
                uint32_t d = c + 1;
                addTri(a, b, c);
                addTri(b, d, c);
            }
        }
    }

    // Tapered cylinder / cone along local +Y from y0 to y1
    void addCylinder(float rBottom, float rTop, float y0, float y1, int segs,
                     const Mat4& xform, const Material& m, bool capBottom = true, bool capTop = true) {
        float dy = y1 - y0;
        float dr = rBottom - rTop;
        uint32_t base = static_cast<uint32_t>(data.vertices.size());
        for (int i = 0; i <= segs; ++i) {
            float a = static_cast<float>(i) / segs * TWO_PI;
            float c = std::cos(a), s = std::sin(a);
            Vec3 nLocal = normalize({c * dy, dr, s * dy});
            Vec3 nWorld = xform.transformDir(nLocal);
            addVertex(xform.transformPoint({rBottom * c, y0, rBottom * s}), nWorld, m);
            addVertex(xform.transformPoint({rTop * c,    y1, rTop * s}),    nWorld, m);
        }
        for (int i = 0; i < segs; ++i) {
            uint32_t b0 = base + i * 2;
            uint32_t t0 = b0 + 1;
            uint32_t b1 = b0 + 2;
            uint32_t t1 = b0 + 3;
            addTri(b0, t0, b1);
            addTri(b1, t0, t1);
        }
        if (capBottom && rBottom > 1e-5f) {
            Vec3 nDown = xform.transformDir({0.0f, -1.0f, 0.0f});
            uint32_t center = addVertex(xform.transformPoint({0.0f, y0, 0.0f}), nDown, m);
            uint32_t ringStart = static_cast<uint32_t>(data.vertices.size());
            for (int i = 0; i <= segs; ++i) {
                float a = static_cast<float>(i) / segs * TWO_PI;
                addVertex(xform.transformPoint({rBottom * std::cos(a), y0, rBottom * std::sin(a)}), nDown, m);
            }
            for (int i = 0; i < segs; ++i) {
                addTri(center, ringStart + i, ringStart + i + 1);
            }
        }
        if (capTop && rTop > 1e-5f) {
            Vec3 nUp = xform.transformDir({0.0f, 1.0f, 0.0f});
            uint32_t center = addVertex(xform.transformPoint({0.0f, y1, 0.0f}), nUp, m);
            uint32_t ringStart = static_cast<uint32_t>(data.vertices.size());
            for (int i = 0; i <= segs; ++i) {
                float a = static_cast<float>(i) / segs * TWO_PI;
                addVertex(xform.transformPoint({rTop * std::cos(a), y1, rTop * std::sin(a)}), nUp, m);
            }
            for (int i = 0; i < segs; ++i) {
                addTri(center, ringStart + i + 1, ringStart + i);
            }
        }
    }

    // Torus in XZ plane centered at origin
    void addTorus(float majorR, float minorR, int majorSegs, int minorSegs,
                  const Mat4& xform, const Material& m) {
        uint32_t base = static_cast<uint32_t>(data.vertices.size());
        for (int i = 0; i <= majorSegs; ++i) {
            float u = static_cast<float>(i) / majorSegs * TWO_PI;
            float cu = std::cos(u), su = std::sin(u);
            for (int j = 0; j <= minorSegs; ++j) {
                float v = static_cast<float>(j) / minorSegs * TWO_PI;
                float cv = std::cos(v), sv = std::sin(v);
                float r = majorR + minorR * cv;
                Vec3 p = {r * cu, minorR * sv, r * su};
                Vec3 n = {cv * cu, sv, cv * su};
                addVertex(xform.transformPoint(p), xform.transformDir(n), m);
            }
        }
        int stride = minorSegs + 1;
        for (int i = 0; i < majorSegs; ++i) {
            for (int j = 0; j < minorSegs; ++j) {
                uint32_t a = base + i * stride + j;
                uint32_t b = a + stride;
                uint32_t c = a + 1;
                uint32_t d = b + 1;
                addTri(a, c, b);
                addTri(b, c, d);
            }
        }
    }

    // Tube connecting two 3D points a -> b with radius r0 -> r1
    void addTube(const Vec3& a, const Vec3& b, float r0, float r1, int segs, const Material& m, bool caps = true) {
        Vec3 dir = b - a;
        float len = length(dir);
        if (len < 1e-5f) return;
        Vec3 yAxis = dir / len;
        Vec3 ref = (std::fabs(yAxis.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
        Vec3 xAxis = normalize(cross(ref, yAxis));
        Vec3 zAxis = cross(xAxis, yAxis);

        Mat4 xf = Mat4::identity();
        xf.at(0, 0) = xAxis.x; xf.at(0, 1) = xAxis.y; xf.at(0, 2) = xAxis.z;
        xf.at(1, 0) = yAxis.x; xf.at(1, 1) = yAxis.y; xf.at(1, 2) = yAxis.z;
        xf.at(2, 0) = zAxis.x; xf.at(2, 1) = zAxis.y; xf.at(2, 2) = zAxis.z;
        xf.at(3, 0) = a.x;     xf.at(3, 1) = a.y;     xf.at(3, 2) = a.z;
        addCylinder(r0, r1, 0.0f, len, segs, xf, m, caps, caps);
    }

    // Seamless continuous lofted tube along a 3D polyline with parallel-transport frames
    // (zero kinks, notches, or twists at bends!)
    void addSmoothTube(const std::vector<Vec3>& pts, const std::vector<float>& radii,
                       int segs, const Material& m, bool capStart = true, bool capEnd = true) {
        const int rings = static_cast<int>(pts.size());
        if (rings < 2 || static_cast<int>(radii.size()) != rings) return;

        const int stride = segs + 1;
        std::vector<Vec3> ringPos(rings * stride);
        std::vector<Vec3> ringRight(rings);
        std::vector<Vec3> ringUp(rings);
        std::vector<Vec3> ringTan(rings);

        Vec3 right = {1.0f, 0.0f, 0.0f};
        for (int i = 0; i < rings; ++i) {
            Vec3 T;
            if (i == 0) {
                T = normalize(pts[1] - pts[0]);
            } else if (i == rings - 1) {
                T = normalize(pts[rings - 1] - pts[rings - 2]);
            } else {
                Vec3 d0 = normalize(pts[i] - pts[i - 1]);
                Vec3 d1 = normalize(pts[i + 1] - pts[i]);
                Vec3 sum = d0 + d1;
                T = (length(sum) > 1e-4f) ? normalize(sum) : d1;
            }
            ringTan[i] = T;

            if (i == 0) {
                Vec3 ref = (std::fabs(T.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
                right = normalize(cross(ref, T));
            } else {
                Vec3 proj = right - T * dot(right, T);
                if (length(proj) > 1e-4f) {
                    right = normalize(proj);
                } else {
                    Vec3 ref = (std::fabs(T.y) < 0.9f) ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{1.0f, 0.0f, 0.0f};
                    right = normalize(cross(ref, T));
                }
            }
            Vec3 up = normalize(cross(T, right));
            ringRight[i] = right;
            ringUp[i]    = up;

            float rad = std::max(radii[i], 1e-4f);
            for (int j = 0; j <= segs; ++j) {
                float a = static_cast<float>(j) / segs * TWO_PI;
                Vec3 radial = right * std::cos(a) + up * std::sin(a);
                ringPos[i * stride + j] = pts[i] + radial * rad;
            }
        }

        uint32_t base = static_cast<uint32_t>(data.vertices.size());
        for (int i = 0; i < rings; ++i) {
            int iPrev = std::max(0, i - 1);
            int iNext = std::min(rings - 1, i + 1);
            for (int j = 0; j <= segs; ++j) {
                float a = static_cast<float>(j) / segs * TWO_PI;
                Vec3 dPda = ringRight[i] * (-std::sin(a)) + ringUp[i] * std::cos(a);
                Vec3 dPdt = ringPos[iNext * stride + j] - ringPos[iPrev * stride + j];
                Vec3 n = cross(dPda, dPdt);
                if (length(n) < 1e-6f) {
                    n = ringRight[i] * std::cos(a) + ringUp[i] * std::sin(a);
                }
                addVertex(ringPos[i * stride + j], n, m);
            }
        }

        for (int i = 0; i < rings - 1; ++i) {
            for (int j = 0; j < segs; ++j) {
                uint32_t a0 = base + i * stride + j;
                uint32_t a1 = a0 + 1;
                uint32_t b0 = a0 + stride;
                uint32_t b1 = b0 + 1;
                addTri(a0, a1, b0);
                addTri(a1, b1, b0);
            }
        }

        if (capStart && radii.front() > 1e-4f) {
            Vec3 nStart = -ringTan.front();
            uint32_t center = addVertex(pts.front(), nStart, m);
            uint32_t rStart = static_cast<uint32_t>(data.vertices.size());
            for (int j = 0; j <= segs; ++j) {
                addVertex(ringPos[j], nStart, m);
            }
            for (int j = 0; j < segs; ++j) {
                addTri(center, rStart + j + 1, rStart + j);
            }
        }

        if (capEnd && radii.back() > 1e-4f) {
            Vec3 nEnd = ringTan.back();
            uint32_t center = addVertex(pts.back(), nEnd, m);
            uint32_t rStart = static_cast<uint32_t>(data.vertices.size());
            int lastOff = (rings - 1) * stride;
            for (int j = 0; j <= segs; ++j) {
                addVertex(ringPos[lastOff + j], nEnd, m);
            }
            for (int j = 0; j < segs; ++j) {
                addTri(center, rStart + j, rStart + j + 1);
            }
        }
    }
};

} // namespace xmas
