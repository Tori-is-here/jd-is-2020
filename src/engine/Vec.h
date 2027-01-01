#ifndef ENGINE_VEC_H
#define ENGINE_VEC_H

#include "Archive.h"
#include "FloatMath.h"

#include <math.h>

namespace engine {

struct Vec2 {
    static const Vec2 c_xAxis;
    static const Vec2 c_yAxis;
    static const Vec2 c_zero;
    static const Vec2 c_up;
    static const Vec2 c_right;
    static const Vec2 c_one;
    static const Vec2 c_infinity;

    Vec2() {}
    f32& GetX() { return m_x; }
    f32& GetY() { return m_y; }
    const f32& GetX() const { return m_x; }
    const f32& GetY() const { return m_y; }
    Vec2(f32 x, f32 y) : m_x(x), m_y(y) {}
    Vec2(const Vec2& x)
    {
        register const Vec2* from = &x;
        register Vec2* to = this;
        register FloatPair value;
        asm
        {
            psq_l value, 0(from), 0, 0
            psq_st value, 0(to), 0, 0
        }
    }
    Vec2(FloatPair x) { Store(x); }

    Vec2& operator=(const Vec2& x)
    {
        FloatPair value = x.Load();
        Store(value);
        return *this;
    }

    bool operator==(const Vec2& x) const { return m_x == x.m_x && m_y == x.m_y; }
    bbool operator!=(const Vec2& x) const { return m_x != x.m_x || m_y != x.m_y; }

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

    inline Vec2& operator+=(const Vec2& x);
    inline Vec2& operator-=(const Vec2& x);
    inline Vec2& operator*=(f32 x);
    inline Vec2& operator*=(const Vec2& x);
    inline Vec2& operator/=(const Vec2& x);

    // Makes the length 1, unless it is about 0
    inline void Normalize();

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

inline FloatPair Multiply2(register FloatPair a, register FloatPair b)
{
    register FloatPair result;
    asm { ps_mul result, a, b }
    return result;
}

inline FloatPair Divide(register FloatPair a, register FloatPair b)
{
    register FloatPair result;
    asm { ps_div result, a, b }
    return result;
}

inline FloatPair Swap(register FloatPair x)
{
    register FloatPair result;
    asm { ps_merge10 result, x, x }
    return result;
}

inline Vec2& Vec2::operator+=(const Vec2& x)
{
    Store(Add(Load(), x.Load()));
    return *this;
}
inline Vec2& Vec2::operator-=(const Vec2& x)
{
    Store(Subtract(Load(), x.Load()));
    return *this;
}
inline Vec2& Vec2::operator*=(f32 x)
{
    Store(Multiply(Load(), x));
    return *this;
}
inline Vec2& Vec2::operator*=(const Vec2& x)
{
    register Vec2* to = this;
    register const Vec2* with = &x;
    register FloatPair a, b;
    asm
    {
        psq_l a, 0(to), 0, 0
        psq_l b, 0(with), 0, 0
        ps_mul b, a, b
        psq_st b, 0(to), 0, 0
    }
    return *this;
}
inline Vec2& Vec2::operator/=(const Vec2& x)
{
    register Vec2* to = this;
    register const Vec2* with = &x;
    register FloatPair a, b;
    asm
    {
        psq_l a, 0(to), 0, 0
        psq_l b, 0(with), 0, 0
        ps_div b, a, b
        psq_st b, 0(to), 0, 0
    }
    return *this;
}
inline Vec2 operator+(const Vec2& a, const Vec2& b)
{
    FloatPair y = b.Load();
    return Add(a.Load(), y);
}
inline Vec2 operator-(const Vec2& a, const Vec2& b)
{
    FloatPair x = a.Load(), y = b.Load();
    return Subtract(x, y);
}
// The same as the operator, but compiled in another way
inline Vec2 SubtractEach(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair x, y;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_sub y, x, y
    }
    return y;
}
inline Vec2 SubtractPairs(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair result, x, y;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_sub result, x, y
    }
    return result;
}
inline Vec2 AddPairs(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair result, x, y;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_add result, x, y
    }
    return result;
}
inline Vec2 AddEach(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair x, y;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_add y, x, y
    }
    return y;
}
inline FloatPair MultiplyAdd(register FloatPair a, register f32 b, register FloatPair c)
{
    register FloatPair result;
    asm { ps_madds0 result, a, b, c }
    return result;
}
inline Vec2 operator*(const Vec2& a, f32 b) { return Multiply(a.Load(), b); }
inline Vec2 operator*(f32 a, const Vec2& b) { return Multiply(b.Load(), a); }
// The same as the operator, but compiled in another way
inline Vec2 MultiplyAll(const Vec2& a, register f32 b)
{
    register const Vec2* from = &a;
    register FloatPair x;
    asm
    {
        psq_l x, 0(from), 0, 0
        ps_muls0 x, x, b
    }
    return x;
}
inline Vec2 operator*(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair result, x, y;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_mul result, x, y
    }
    return result;
}
// The same as the operator, but compiled in another way
inline Vec2 MultiplyEach(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair x, y;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_mul y, x, y
    }
    return y;
}
inline Vec2 operator/(const Vec2& a, const Vec2& b)
{
    FloatPair y = b.Load();
    return Divide(a.Load(), y);
}

// Two times the same number
inline FloatPair Repeat(register f32 x)
{
    register FloatPair result;
    asm { ps_merge00 result, x, x }
    return result;
}

// a where x isn't negative, or b
inline FloatPair Select(register FloatPair x, register FloatPair a, register FloatPair b)
{
    register FloatPair result;
    asm { ps_sel result, x, a, b }
    return result;
}

// The smaller, or larger, of each element
inline Vec2 GetMin(const Vec2& a, const Vec2& b)
{
    FloatPair x = a.Load(), y = b.Load();
    return Select(Subtract(y, x), x, y);
}
inline Vec2 GetMax(const Vec2& a, const Vec2& b)
{
    FloatPair x = a.Load(), y = b.Load();
    return Select(Subtract(y, x), y, x);
}

inline Vec2 GetAbsolute(const Vec2& x)
{
    register FloatPair value = x.Load();
    asm { ps_abs value, value }
    return value;
}

// The same, with the result in x
inline void SetMin(Vec2& x, const Vec2& a, const Vec2& b)
{
    FloatPair first = a.Load(), second = b.Load();
    x.Store(Select(Subtract(first, second), second, first));
}
inline void SetMax(Vec2& x, const Vec2& a, const Vec2& b)
{
    FloatPair first = a.Load(), second = b.Load();
    x.Store(Select(Subtract(first, second), first, second));
}

// Move the bound if x is beyond it
inline void ExtendMin(Vec2& bound, const Vec2& x)
{
    register const Vec2* from = &x;
    register Vec2* to = &bound;
    register FloatPair position, old, difference, result;
    asm
    {
        psq_l position, 0(from), 0, 0
        psq_l old, 0(to), 0, 0
        ps_sub difference, position, old
        ps_sel result, difference, old, position
        psq_st result, 0(to), 0, 0
    }
}
inline void ExtendMax(Vec2& bound, const Vec2& x)
{
    register const Vec2* from = &x;
    register Vec2* to = &bound;
    register FloatPair position, old, difference, result;
    asm
    {
        psq_l position, 0(from), 0, 0
        psq_l old, 0(to), 0, 0
        ps_sub difference, position, old
        ps_sel result, difference, position, old
        psq_st result, 0(to), 0, 0
    }
}

// The same, but compiled in another way
inline void IncludeMin(Vec2& bound, const Vec2& x)
{
    register Vec2* to = &bound;
    register const Vec2* from = &x;
    register FloatPair position, old, difference;
    asm
    {
        psq_l old, 0(to), 0, 0
        psq_l position, 0(from), 0, 0
        ps_sub difference, position, old
        ps_sel old, difference, old, position
        psq_st old, 0(to), 0, 0
    }
}
inline void IncludeMax(Vec2& bound, const Vec2& x)
{
    register Vec2* to = &bound;
    register const Vec2* from = &x;
    register FloatPair position, old, difference;
    asm
    {
        psq_l old, 0(to), 0, 0
        psq_l position, 0(from), 0, 0
        ps_sub difference, position, old
        ps_sel old, difference, position, old
        psq_st old, 0(to), 0, 0
    }
}

// The direction is that of the x axis after the rotation
inline Vec2 Rotate(const Vec2& x, const Vec2& direction)
{
    register const f32* from = &x.m_x;
    register const f32* by = &direction.m_x;
    register FloatPair d, normal, a, sum, result;
    asm
    {
        psq_l a, 0(from), 0, 0
        psq_l d, 0(by), 0, 0
        ps_neg normal, d
        ps_muls0 sum, d, a
        ps_merge10 normal, normal, d
        ps_madds1 result, normal, a, sum
    }
    return result;
}

// x after a rotation around the center
inline Vec2 RotateAround(const Vec2& x, const Vec2& center, const Vec2& direction)
{
    Vec2 offset = x - center;
    register const f32* from = &offset.m_x;
    register const f32* by = &direction.m_x;
    register const f32* origin = &center.m_x;
    register FloatPair a, d, normal, swapped, sum, o;
    asm
    {
        psq_l a, 0(from), 0, 0
        psq_l d, 0(by), 0, 0
        psq_l o, 0(origin), 0, 0
        ps_neg normal, d
        ps_merge10 swapped, a, a
        ps_merge11 normal, normal, d
        ps_madd sum, swapped, normal, o
        ps_madds0 sum, a, d, sum
    }
    return sum;
}

// From a to b. Uses less instructions than the operators
inline Vec2 MixPairs(const Vec2& a, const Vec2& b, f32 position)
{
    FloatPair to = b.Load();
    FloatPair from = a.Load();
    return MultiplyAdd(Subtract(to, from), position, from);
}

// The same with the cosine and sine of the angle
inline Vec2 RotateAround(const Vec2& x, const Vec2& center, f32 cos, f32 sin)
{
    Vec2 sines(-sin, sin);
    register const f32* by = &sines.m_x;
    register const f32* from = &x.m_x;
    register f32 cosine = cos;
    register const f32* origin = &center.m_x;
    register FloatPair a, d, s, m, o;
    asm
    {
        psq_l o, 0(origin), 0, 0
        psq_l a, 0(from), 0, 0
        ps_sub d, a, o
        psq_l s, 0(by), 0, 0
        ps_merge10 m, d, d
        ps_madd m, m, s, o
        ps_madds0 m, d, cosine, m
    }
    return m;
}

// x turned by 90 degrees to the left
inline Vec2 GetNormal(const Vec2& x) { return Vec2(-x.m_y, x.m_x); }

// The x axis after a rotation, with a length of 1
Vec2 GetDirection(f32 angle);
Vec2 GetDirectionFast(f32 angle);  // less exact

inline Vec2 Rotate(const Vec2& x, f32 angle) { return Rotate(x, GetDirection(angle)); }

inline FloatPair Negate(register FloatPair x)
{
    register FloatPair result;
    asm { ps_neg result, x }
    return result;
}
inline Vec2 operator-(const Vec2& x) { return Negate(x.Load()); }

inline f32 GetSum(register FloatPair x)
{
    register f32 result;
    asm { ps_sum0 result, x, x, x }
    return result;
}

// The second element of a, and the first one of b
inline FloatPair Merge10(register FloatPair a, register FloatPair b)
{
    register FloatPair result;
    asm { ps_merge10 result, a, b }
    return result;
}

// x of the first and y of the second
inline Vec2 Merge(const Vec2& x, const Vec2& y)
{
    register FloatPair a = x.Load(), b = y.Load();
    register FloatPair result;
    asm { ps_merge01 result, a, b }
    return result;
}

// The rotation in the other direction
inline Vec2 RotateBack(const Vec2& x, const Vec2& direction)
{
    FloatPair a = x.Load();
    FloatPair normal = Merge10(a, Negate(a));
    FloatPair d = direction.Load();
    return Vec2(GetSum(Multiply2(a, d)), GetSum(Multiply2(normal, d)));
}
inline Vec2 RotateBack(const Vec2& x, f32 angle) { return RotateBack(x, GetDirection(angle)); }

inline f32 Dot(const Vec2& a, const Vec2& b)
{
    register const f32* from = &a.m_x;
    register const f32* with = &b.m_x;
    register FloatPair x, p, y;
    register f32 result;
    asm
    {
        psq_l x, 0(from), 0, 0
        psq_l y, 0(with), 0, 0
        ps_mul p, x, y
        ps_sum0 result, p, p, p
    }
    return result;
}

// The length times itself
inline f32 GetSquaredLength(const Vec2& a)
{
    register const Vec2* from = &a;
    register FloatPair x;
    register f32 result;
    asm
    {
        psq_l x, 0(from), 0, 0
        ps_mul x, x, x
        ps_sum0 result, x, x, x
    }
    return result;
}

// The angle of the x axis after a rotation
// The angle from a to b
inline f32 GetAngle(const Vec2& a, const Vec2& b)
{
    const Vec2& normal = GetNormal(a);
    f32 cos = Dot(a, b);
    f32 sin = Dot(normal, b);
    return atan2(sin, cos);
}

inline f32 GetAngle(const Vec2& x) { return GetAngle(Vec2::c_xAxis, x); }

inline bool IsNearlyEqual(const f32& a, const f32& b, f32 tolerance = 0.00002f) {
    register f32 difference = a - b;
    asm { fabs difference, difference }
    return difference <= tolerance;
}
inline bool IsNearlyEqual(const Vec2& a, const Vec2& b, f32 tolerance = 0.00002f)
{
    return IsNearlyEqual(a.m_x, b.m_x, tolerance) && IsNearlyEqual(a.m_y, b.m_y, tolerance);
}

inline void Vec2::Normalize()
{
    f32 squared = GetSquaredLength(*this);
    if (squared > 1e-10f)
        *this = *this * ReciprocalSqrt(squared);
    else
    {
        m_x = 0.0f;
        m_y = 0.0f;
    }
}

struct Vec3 {
    static const Vec3 c_xAxis;
    static const Vec3 c_yAxis;
    static const Vec3 c_zAxis;
    static const Vec3 c_zero;
    static const Vec3 c_one;
    static const Vec3 c_up;
    static const Vec3 c_right;
    static const Vec3 c_front;
    static const Vec3 c_infinity;
    static const Vec3 c_invalid;

    Vec3() {}
    Vec3(f32 x, f32 y, f32 z) : m_x(x), m_y(y), m_z(z) {}
    Vec3(const Vec2& xy, f32 z) : m_x(xy.m_x), m_y(xy.m_y), m_z(z) {}
    Vec3(const Vec3& x) { *this = x; }

    f32& GetX() { return m_x; }
    f32& GetY() { return m_y; }
    f32& GetZ() { return m_z; }
    const f32& GetX() const { return m_x; }
    const f32& GetY() const { return m_y; }
    const f32& GetZ() const { return m_z; }
    void Set(f32 x, f32 y, f32 z)
    {
        m_x = x;
        m_y = y;
        m_z = z;
    }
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
    Vec3& operator+=(const Vec3& x)
    {
        m_x += x.m_x;
        m_y += x.m_y;
        m_z += x.m_z;
        return *this;
    }
    Vec3& operator-=(const Vec3& x)
    {
        m_x -= x.m_x;
        m_y -= x.m_y;
        m_z -= x.m_z;
        return *this;
    }
    Vec3& operator*=(f32 x)
    {
        m_x *= x;
        m_y *= x;
        m_z *= x;
        return *this;
    }
    Vec3 operator+(const Vec3& x) const { return Vec3(m_x + x.m_x, m_y + x.m_y, m_z + x.m_z); }
    Vec3 operator-(const Vec3& x) const { return Vec3(m_x - x.m_x, m_y - x.m_y, m_z - x.m_z); }
    Vec3 operator-() const { return Vec3(-m_x, -m_y, -m_z); }
    bool operator==(const Vec3& x) const { return m_x == x.m_x && m_y == x.m_y && m_z == x.m_z; }
    // The same as !=, but compiled in another way
    bbool Differs(const Vec3& x) const { return m_x != x.m_x || m_y != x.m_y || m_z != x.m_z; }
    bbool operator!=(const Vec3& x) const
    {
        bbool changed = 1, result = 1;
        if (m_x == x.m_x && m_y == x.m_y)
            changed = 0;
        if (!changed && m_z == x.m_z)
            result = 0;
        return result;
    }

    f32 GetSquaredLength() const { return m_x * m_x + m_y * m_y + m_z * m_z; }
    f32 GetLength() const { return Sqrt(m_x * m_x + m_y * m_y + m_z * m_z); }

    void SetCross(const Vec3& a, const Vec3& b)
    {
        m_x = a.m_y * b.m_z - a.m_z * b.m_y;
        m_y = a.m_z * b.m_x - a.m_x * b.m_z;
        m_z = a.m_x * b.m_y - a.m_y * b.m_x;
    }
    // Makes the length 1, unless it is 0
    void Normalize()
    {
        f32 squared = GetSquaredLength();
        if (0.0f != squared)
        {
            f32 scale = ReciprocalSqrt(squared);
            m_x *= scale;
            m_y *= scale;
            m_z *= scale;
        }
        else
        {
            m_x = 0.0f;
            m_y = 0.0f;
            m_z = 0.0f;
        }
    }

    Vec3 GetNormalized() const
    {
        Vec3 result(*this);
        result.Normalize();
        return result;
    }

    void Serialize(Archive& archive)
    {
        archive.Serialize(m_x);
        archive.Serialize(m_y);
        archive.Serialize(m_z);
    }

    f32 m_x, m_y, m_z;
};

inline Vec3 operator*(const Vec3& a, f32 b) { return Vec3(a.m_x * b, a.m_y * b, a.m_z * b); }
inline Vec3 operator*(f32 a, const Vec3& b) { return Vec3(a * b.m_x, a * b.m_y, a * b.m_z); }
inline Vec3 operator*(const Vec3& a, const Vec3& b) { return Vec3(a.m_x * b.m_x, a.m_y * b.m_y, a.m_z * b.m_z); }
inline Vec3 operator/(const Vec3& a, const Vec3& b) { return Vec3(a.m_x / b.m_x, a.m_y / b.m_y, a.m_z / b.m_z); }
inline bool IsNearlyEqual(const Vec3& a, const Vec3& b, f32 tolerance = 0.00002f)
{
    return AbsSingle(a.m_x - b.m_x) <= tolerance && AbsSingle(a.m_y - b.m_y) <= tolerance && AbsSingle(a.m_z - b.m_z) <= tolerance;
}
inline f32 Dot(const Vec3& a, const Vec3& b) { return a.m_x * b.m_x + a.m_y * b.m_y + a.m_z * b.m_z; }

}  // namespace engine

#endif  // ENGINE_VEC_H
