#ifndef ENGINE_VEC_H
#define ENGINE_VEC_H

#include "Archive.h"
#include "FloatMath.h"

namespace engine {

struct Vec2 {
    Vec2() {}
    Vec2(f32 x, f32 y) : m_x(x), m_y(y) {}

    void Serialize(Archive& archive)
    {
        archive.Serialize(m_x);
        archive.Serialize(m_y);
    }

    f32 m_x, m_y;
};

struct Vec3 {
    static const Vec3 c_zero;

    Vec3() {}
    Vec3(f32 x, f32 y, f32 z) : m_x(x), m_y(y), m_z(z) {}
    Vec3(const Vec3& x) { *this = x; }

    void Copy(const Vec3& x) { Assign(x); }
    void Assign(const Vec3& x)
    {
        m_x = x.m_x;
        m_y = x.m_y;
        m_z = x.m_z;
    }
    Vec3& operator=(const Vec3& x)
    {
        Copy(x);
        return *this;
    }
    Vec3 operator+(const Vec3& x) const { return Vec3(m_x + x.m_x, m_y + x.m_y, m_z + x.m_z); }
    Vec3 operator-(const Vec3& x) const { return Vec3(m_x - x.m_x, m_y - x.m_y, m_z - x.m_z); }

    f32 GetLength() const { return Sqrt(m_x * m_x + m_y * m_y + m_z * m_z); }

    void Serialize(Archive& archive)
    {
        archive.Serialize(m_x);
        archive.Serialize(m_y);
        archive.Serialize(m_z);
    }

    f32 m_x, m_y, m_z;
};

inline Vec3 operator*(f32 a, const Vec3& b) { return Vec3(a * b.m_x, a * b.m_y, a * b.m_z); }

}  // namespace engine

#endif  // ENGINE_VEC_H
