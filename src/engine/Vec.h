#ifndef ENGINE_VEC_H
#define ENGINE_VEC_H

#include "Archive.h"
#include "FloatMath.h"

namespace engine {

typedef __vec2x32float__ FloatPair;  // two numbers in one register

struct Vec2 {
    Vec2() {}
    Vec2(f32 x, f32 y) : m_x(x), m_y(y) {}
    Vec2(const Vec2& x) { Store(x.Load()); }
    Vec2(FloatPair x) { Store(x); }

    Vec2& operator=(const Vec2& x)
    {
        Store(x.Load());
        return *this;
    }

    FloatPair Load() const
    {
        register const Vec2* from = this;
        register FloatPair result;
        asm { psq_l result, 0(from), 0, 0 }
        return result;
    }
    void Store(register FloatPair x)
    {
        register Vec2* to = this;
        asm { psq_st x, 0(to), 0, 0 }
    }

    void Serialize(Archive& archive)
    {
        archive.Serialize(m_x);
        archive.Serialize(m_y);
    }

    f32 m_x, m_y;
};

inline FloatPair Multiply(register FloatPair a, register f32 b)
{
    register FloatPair result;
    asm { ps_muls0 result, a, b }
    return result;
}

inline FloatPair Add(register FloatPair a, register FloatPair b)
{
    register FloatPair result;
    asm { ps_add result, a, b }
    return result;
}

inline FloatPair Subtract(register FloatPair a, register FloatPair b)
{
    register FloatPair result;
    asm { ps_sub result, a, b }
    return result;
}

inline Vec2 operator+(const Vec2& a, const Vec2& b) { return Add(a.Load(), b.Load()); }
inline Vec2 operator-(const Vec2& a, const Vec2& b) { return Subtract(a.Load(), b.Load()); }
inline Vec2 operator*(const Vec2& a, f32 b) { return Multiply(a.Load(), b); }
inline Vec2 operator*(f32 a, const Vec2& b) { return Multiply(b.Load(), a); }

// The x axis after a rotation, with a length of 1
Vec2 GetDirection(f32 angle);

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
