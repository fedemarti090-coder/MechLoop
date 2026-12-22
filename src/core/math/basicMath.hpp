#pragma once

#include <cmath>
#include <cstdint>

namespace mech::core::math
{

    constexpr float kPi = 3.14159265358979323846f;
    constexpr float kDegToRad = kPi / 180.0f;
    constexpr float kRadToDeg = 180.0f / kPi;

    inline float radians(float deg) noexcept { return deg * kDegToRad; }
    inline float degrees(float rad) noexcept { return rad * kRadToDeg; }

    struct Vec2
    {
        float x = 0.0f;
        float y = 0.0f;

        constexpr Vec2() noexcept = default;
        constexpr Vec2(float x_, float y_) noexcept : x(x_), y(y_) {}

        constexpr Vec2 operator+(const Vec2 &o) const noexcept { return {x + o.x, y + o.y}; }
        constexpr Vec2 operator-(const Vec2 &o) const noexcept { return {x - o.x, y - o.y}; }
        constexpr Vec2 operator*(float s) const noexcept { return {x * s, y * s}; }
    };

    struct Vec3
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;

        constexpr Vec3() noexcept = default;
        constexpr Vec3(float s) noexcept : x(s), y(s), z(s) {}
        constexpr Vec3(float x_, float y_, float z_) noexcept : x(x_), y(y_), z(z_) {}

        constexpr Vec3 operator+(const Vec3 &o) const noexcept { return {x + o.x, y + o.y, z + o.z}; }
        constexpr Vec3 operator-(const Vec3 &o) const noexcept { return {x - o.x, y - o.y, z - o.z}; }
        constexpr Vec3 operator-() const noexcept { return {-x, -y, -z}; }
        constexpr Vec3 operator*(float s) const noexcept { return {x * s, y * s, z * s}; }
        constexpr Vec3 operator/(float s) const noexcept { return {x / s, y / s, z / s}; }

        Vec3 &operator+=(const Vec3 &o) noexcept
        {
            x += o.x;
            y += o.y;
            z += o.z;
            return *this;
        }
        Vec3 &operator-=(const Vec3 &o) noexcept
        {
            x -= o.x;
            y -= o.y;
            z -= o.z;
            return *this;
        }
        Vec3 &operator*=(float s) noexcept
        {
            x *= s;
            y *= s;
            z *= s;
            return *this;
        }
    };

    inline constexpr Vec3 operator*(float s, const Vec3 &v) noexcept { return v * s; }

    inline constexpr float dot(const Vec3 &a, const Vec3 &b) noexcept
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    inline constexpr Vec3 cross(const Vec3 &a, const Vec3 &b) noexcept
    {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
    }

    inline float lengthSq(const Vec3 &v) noexcept { return dot(v, v); }
    inline float length(const Vec3 &v) noexcept { return std::sqrt(lengthSq(v)); }

    inline Vec3 normalize(const Vec3 &v) noexcept
    {
        const float len = length(v);
        return (len > 1e-8f) ? (v / len) : Vec3{0.0f, 0.0f, 0.0f};
    }

    struct Vec4
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float w = 0.0f;

        constexpr Vec4() noexcept = default;
        constexpr Vec4(float x_, float y_, float z_, float w_) noexcept : x(x_), y(y_), z(z_), w(w_) {}
        constexpr Vec4(const Vec3 &v, float w_) noexcept : x(v.x), y(v.y), z(v.z), w(w_) {}
    };

    // Column-major 4x4 matrix: element at (row, col) is m[col * 4 + row].
    struct Mat4
    {
        float m[16]{};

        static constexpr Mat4 identity() noexcept
        {
            Mat4 out{};
            out.m[0] = 1.0f;
            out.m[5] = 1.0f;
            out.m[10] = 1.0f;
            out.m[15] = 1.0f;
            return out;
        }

        static constexpr Mat4 zero() noexcept { return Mat4{}; }

        constexpr float &at(int row, int col) noexcept { return m[col * 4 + row]; }
        constexpr float at(int row, int col) const noexcept { return m[col * 4 + row]; }

        constexpr Mat4 operator*(const Mat4 &rhs) const noexcept
        {
            Mat4 out{};
            for (int col = 0; col < 4; ++col)
            {
                for (int row = 0; row < 4; ++row)
                {
                    float sum = 0.0f;
                    for (int k = 0; k < 4; ++k)
                    {
                        sum += at(row, k) * rhs.at(k, col);
                    }
                    out.at(row, col) = sum;
                }
            }
            return out;
        }

        constexpr Vec4 operator*(const Vec4 &v) const noexcept
        {
            return {
                at(0, 0) * v.x + at(0, 1) * v.y + at(0, 2) * v.z + at(0, 3) * v.w,
                at(1, 0) * v.x + at(1, 1) * v.y + at(1, 2) * v.z + at(1, 3) * v.w,
                at(2, 0) * v.x + at(2, 1) * v.y + at(2, 2) * v.z + at(2, 3) * v.w,
                at(3, 0) * v.x + at(3, 1) * v.y + at(3, 2) * v.z + at(3, 3) * v.w};
        }
    };

    inline constexpr Mat4 translate(const Vec3 &t) noexcept
    {
        Mat4 out = Mat4::identity();
        out.m[12] = t.x;
        out.m[13] = t.y;
        out.m[14] = t.z;
        return out;
    }

    inline constexpr Mat4 scale(const Vec3 &s) noexcept
    {
        Mat4 out{};
        out.m[0] = s.x;
        out.m[5] = s.y;
        out.m[10] = s.z;
        out.m[15] = 1.0f;
        return out;
    }

    inline Mat4 rotateX(float rad) noexcept
    {
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        Mat4 out = Mat4::identity();
        out.m[5] = c;
        out.m[6] = s;
        out.m[9] = -s;
        out.m[10] = c;
        return out;
    }

    inline Mat4 rotateY(float rad) noexcept
    {
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        Mat4 out = Mat4::identity();
        out.m[0] = c;
        out.m[2] = -s;
        out.m[8] = s;
        out.m[10] = c;
        return out;
    }

    inline Mat4 rotateZ(float rad) noexcept
    {
        const float c = std::cos(rad);
        const float s = std::sin(rad);
        Mat4 out = Mat4::identity();
        out.m[0] = c;
        out.m[1] = s;
        out.m[4] = -s;
        out.m[5] = c;
        return out;
    }

    // Right-handed lookAt.
    inline Mat4 lookAt(const Vec3 &eye, const Vec3 &center, const Vec3 &up) noexcept
    {
        const Vec3 f = normalize(center - eye);
        const Vec3 s = normalize(cross(f, up));
        const Vec3 u = cross(s, f);

        Mat4 out = Mat4::identity();
        out.at(0, 0) = s.x;
        out.at(1, 0) = s.y;
        out.at(2, 0) = s.z;

        out.at(0, 1) = u.x;
        out.at(1, 1) = u.y;
        out.at(2, 1) = u.z;

        out.at(0, 2) = -f.x;
        out.at(1, 2) = -f.y;
        out.at(2, 2) = -f.z;

        out.at(0, 3) = -dot(s, eye);
        out.at(1, 3) = -dot(u, eye);
        out.at(2, 3) = dot(f, eye);
        return out;
    }

    // Vulkan-friendly perspective (right-handed, depth in [0, 1], Y flipped).
    inline Mat4 perspectiveVulkan(float fovYRad, float aspect, float zNear, float zFar) noexcept
    {
        const float f = 1.0f / std::tan(fovYRad * 0.5f);
        Mat4 out{};
        out.at(0, 0) = f / aspect;
        out.at(1, 1) = -f;
        out.at(2, 2) = zFar / (zNear - zFar);
        out.at(3, 2) = -1.0f;
        out.at(2, 3) = (zNear * zFar) / (zNear - zFar);
        return out;
    }

    struct Quat
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        float w = 1.0f;

        static Quat fromAxisAngle(const Vec3 &axis, float rad) noexcept
        {
            const Vec3 n = normalize(axis);
            const float half = rad * 0.5f;
            const float s = std::sin(half);
            return {n.x * s, n.y * s, n.z * s, std::cos(half)};
        }

        Mat4 toMat4() const noexcept
        {
            const float xx = x * x, yy = y * y, zz = z * z;
            const float xy = x * y, xz = x * z, yz = y * z;
            const float wx = w * x, wy = w * y, wz = w * z;

            Mat4 out = Mat4::identity();
            out.at(0, 0) = 1.0f - 2.0f * (yy + zz);
            out.at(1, 0) = 2.0f * (xy + wz);
            out.at(2, 0) = 2.0f * (xz - wy);

            out.at(0, 1) = 2.0f * (xy - wz);
            out.at(1, 1) = 1.0f - 2.0f * (xx + zz);
            out.at(2, 1) = 2.0f * (yz + wx);

            out.at(0, 2) = 2.0f * (xz + wy);
            out.at(1, 2) = 2.0f * (yz - wx);
            out.at(2, 2) = 1.0f - 2.0f * (xx + yy);
            return out;
        }
    };

} // namespace mech::core::math