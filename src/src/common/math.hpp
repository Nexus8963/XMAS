#pragma once

#include <cmath>
#include <cstdint>
#include <algorithm>

namespace xmas {

inline constexpr float PI      = 3.14159265358979323846f;
inline constexpr float TWO_PI  = 6.28318530717958647692f;
inline constexpr float HALF_PI = 1.57079632679489661923f;

struct Vec2 {
    float x = 0.0f, y = 0.0f;
    constexpr Vec2() = default;
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}
    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
};

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    constexpr Vec3() = default;
    constexpr Vec3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    explicit constexpr Vec3(float s) : x(s), y(s), z(s) {}

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator-() const { return {-x, -y, -z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(float s) const { return {x / s, y / s, z / s}; }
    Vec3 operator*(const Vec3& o) const { return {x * o.x, y * o.y, z * o.z}; }
    Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    Vec3& operator-=(const Vec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    Vec3& operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
};

inline Vec3 operator*(float s, const Vec3& v) { return v * s; }

inline float dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(const Vec3& a, const Vec3& b) {
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline float length(const Vec3& v) {
    return std::sqrt(dot(v, v));
}

inline Vec3 normalize(const Vec3& v) {
    float len = length(v);
    if (len < 1e-7f) return {0.0f, 1.0f, 0.0f};
    return v / len;
}

inline float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

inline Vec3 lerp(const Vec3& a, const Vec3& b, float t) {
    return a * (1.0f - t) + b * t;
}

struct Vec4 {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 0.0f;
    constexpr Vec4() = default;
    constexpr Vec4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    constexpr Vec4(const Vec3& v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
};

// Column-major 4x4 matrix (m[col * 4 + row]).
// Matches GLSL `mat4` and HLSL default `column_major float4x4` with `mul(M, v)`.
struct Mat4 {
    float m[16] = {};

    static Mat4 identity() {
        Mat4 r{};
        r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
        return r;
    }

    float& at(int col, int row) { return m[col * 4 + row]; }
    float  at(int col, int row) const { return m[col * 4 + row]; }

    Mat4 operator*(const Mat4& b) const {
        Mat4 r{};
        for (int c = 0; c < 4; ++c) {
            for (int row = 0; row < 4; ++row) {
                float sum = 0.0f;
                for (int k = 0; k < 4; ++k) {
                    sum += at(k, row) * b.at(c, k);
                }
                r.at(c, row) = sum;
            }
        }
        return r;
    }

    Vec3 transformPoint(const Vec3& p) const {
        return {
            m[0] * p.x + m[4] * p.y + m[8]  * p.z + m[12],
            m[1] * p.x + m[5] * p.y + m[9]  * p.z + m[13],
            m[2] * p.x + m[6] * p.y + m[10] * p.z + m[14]
        };
    }

    Vec3 transformDir(const Vec3& d) const {
        return {
            m[0] * d.x + m[4] * d.y + m[8]  * d.z,
            m[1] * d.x + m[5] * d.y + m[9]  * d.z,
            m[2] * d.x + m[6] * d.y + m[10] * d.z
        };
    }

    static Mat4 translate(const Vec3& t) {
        Mat4 r = identity();
        r.m[12] = t.x;
        r.m[13] = t.y;
        r.m[14] = t.z;
        return r;
    }

    static Mat4 scale(const Vec3& s) {
        Mat4 r{};
        r.m[0]  = s.x;
        r.m[5]  = s.y;
        r.m[10] = s.z;
        r.m[15] = 1.0f;
        return r;
    }

    static Mat4 scale(float s) { return scale({s, s, s}); }

    static Mat4 rotateX(float a) {
        Mat4 r = identity();
        float c = std::cos(a), s = std::sin(a);
        r.at(1, 1) = c;  r.at(2, 1) = -s;
        r.at(1, 2) = s;  r.at(2, 2) = c;
        return r;
    }

    static Mat4 rotateY(float a) {
        Mat4 r = identity();
        float c = std::cos(a), s = std::sin(a);
        r.at(0, 0) = c;  r.at(2, 0) = s;
        r.at(0, 2) = -s; r.at(2, 2) = c;
        return r;
    }

    static Mat4 rotateZ(float a) {
        Mat4 r = identity();
        float c = std::cos(a), s = std::sin(a);
        r.at(0, 0) = c;  r.at(1, 0) = -s;
        r.at(0, 1) = s;  r.at(1, 1) = c;
        return r;
    }

    // Right-handed lookAt
    static Mat4 lookAt(const Vec3& eye, const Vec3& target, const Vec3& up) {
        Vec3 f = normalize(target - eye);
        Vec3 s = normalize(cross(f, up));
        Vec3 u = cross(s, f);

        Mat4 r = identity();
        r.at(0, 0) = s.x;  r.at(1, 0) = s.y;  r.at(2, 0) = s.z;
        r.at(0, 1) = u.x;  r.at(1, 1) = u.y;  r.at(2, 1) = u.z;
        r.at(0, 2) = -f.x; r.at(1, 2) = -f.y; r.at(2, 2) = -f.z;
        r.at(3, 0) = -dot(s, eye);
        r.at(3, 1) = -dot(u, eye);
        r.at(3, 2) =  dot(f, eye);
        return r;
    }

    // Right-handed perspective with depth in [0, 1] (works identically in DX12 and
    // Vulkan with negative viewport height).
    static Mat4 perspectiveZO(float fovYRad, float aspect, float zNear, float zFar) {
        float f = 1.0f / std::tan(fovYRad * 0.5f);
        Mat4 r{};
        r.at(0, 0) = f / aspect;
        r.at(1, 1) = f;
        r.at(2, 2) = zFar / (zNear - zFar);
        r.at(2, 3) = -1.0f;
        r.at(3, 2) = (zFar * zNear) / (zNear - zFar);
        return r;
    }
};

} // namespace xmas
