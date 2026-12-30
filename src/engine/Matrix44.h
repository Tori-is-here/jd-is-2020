#ifndef ENGINE_MATRIX44_H
#define ENGINE_MATRIX44_H

#include "Vec.h"

namespace engine {

// Has no constructors, so that it is copied like plain data
struct Vec4 {
    static const Vec4 c_xAxis;
    static const Vec4 c_yAxis;
    static const Vec4 c_zAxis;
    static const Vec4 c_wAxis;

    const f32& GetX() const { return m_x; }
    const f32& GetY() const { return m_y; }
    f32& operator[](u32 i) { return *reinterpret_cast<f32*>(reinterpret_cast<u8*>(this) + i * sizeof(f32)); }

    union {
        struct {
            f32 m_x, m_y, m_z, m_w;
        };
        f32 m_values[4];
    };
};

// Vec4 itself has no constructors, so that it is copied like plain data
struct NewVec4 : public Vec4 {
    NewVec4(f32 x, f32 y, f32 z, f32 w)
    {
        m_x = x;
        m_y = y;
        m_z = z;
        m_w = w;
    }
};
inline Vec4 MakeVec4(f32 x, f32 y, f32 z, f32 w)
{
    return NewVec4(x, y, z, w);
}

inline Vec4 operator-(const Vec4& x)
{
    Vec4 result;
    result.m_x = -x.m_x;
    result.m_y = -x.m_y;
    result.m_z = -x.m_z;
    result.m_w = -x.m_w;
    return result;
}

inline Vec4 operator+(const Vec4& a, const Vec4& b)
{
    return NewVec4(a.m_x + b.m_x, a.m_y + b.m_y, a.m_z + b.m_z, a.m_w + b.m_w);
}
inline Vec4 operator-(const Vec4& a, const Vec4& b)
{
    return NewVec4(a.m_x - b.m_x, a.m_y - b.m_y, a.m_z - b.m_z, a.m_w - b.m_w);
}

inline Vec4 Splat(f32 x)
{
    return NewVec4(x, x, x, x);
}
inline Vec4 operator*(const Vec4& a, const Vec4& b)
{
    return NewVec4(a.GetX() * b.GetX(), a.GetY() * b.GetY(), a.m_z * b.m_z, a.m_w * b.m_w);
}
inline Vec4 operator*(const Vec4& a, f32 b) { return a * Splat(b); }

// The rows are the axes and then the translation, for a vector on the left
struct Matrix44 {
    void SetIdentity()
    {
        m_rows[0].m_x = 1.0f;
        m_rows[0].m_y = 0.0f;
        m_rows[0].m_z = 0.0f;
        m_rows[0].m_w = 0.0f;
        m_rows[1].m_x = 0.0f;
        m_rows[1].m_y = 1.0f;
        m_rows[1].m_z = 0.0f;
        m_rows[1].m_w = 0.0f;
        m_rows[2].m_x = 0.0f;
        m_rows[2].m_y = 0.0f;
        m_rows[2].m_z = 1.0f;
        m_rows[2].m_w = 0.0f;
        m_rows[3].m_x = 0.0f;
        m_rows[3].m_y = 0.0f;
        m_rows[3].m_z = 0.0f;
        m_rows[3].m_w = 1.0f;
    }
    void SetScale(const Vec3& x)
    {
        SetIdentity();
        m_rows[0] = m_rows[0] * x.m_x;
        m_rows[1] = m_rows[1] * x.m_y;
        m_rows[2] = m_rows[2] * x.m_z;
    }
    void SetTranslation(const Vec3& x)
    {
        SetIdentity();
        m_rows[3].m_x = x.m_x;
        m_rows[3].m_y = x.m_y;
        m_rows[3].m_z = x.m_z;
        m_rows[3].m_w = 1.0f;
    }
    void SetRotationX(f32 angle)
    {
        f32 cos, sin;
        SinCos(cos, sin, angle);
        m_rows[0] = Vec4::c_xAxis;
        m_rows[1] = MakeVec4(0.0f, cos, sin, 0.0f);
        m_rows[2] = MakeVec4(0.0f, -sin, cos, 0.0f);
        m_rows[3] = Vec4::c_wAxis;
    }
    void SetRotationY(f32 angle)
    {
        f32 cos, sin;
        SinCos(cos, sin, angle);
        m_rows[0] = MakeVec4(cos, 0.0f, -sin, 0.0f);
        m_rows[1] = Vec4::c_yAxis;
        m_rows[2] = MakeVec4(sin, 0.0f, cos, 0.0f);
        m_rows[3] = Vec4::c_wAxis;
    }
    void SetRotationZ(f32 angle)
    {
        f32 cos, sin;
        SinCos(cos, sin, angle);
        m_rows[0] = MakeVec4(cos, sin, 0.0f, 0.0f);
        m_rows[1] = MakeVec4(-sin, cos, 0.0f, 0.0f);
        m_rows[2] = Vec4::c_zAxis;
        m_rows[3] = Vec4::c_wAxis;
    }
    // These change the other rows only
    void Scale(const Vec3& x)
    {
        m_rows[0] = m_rows[0] * Splat(x.m_x);
        m_rows[1] = m_rows[1] * Splat(x.m_y);
        m_rows[2] = m_rows[2] * Splat(x.m_z);
    }
    void SetPosition(const Vec3& x)
    {
        (*this)[3].m_x = x.m_x;
        (*this)[3].m_y = x.m_y;
        (*this)[3].m_z = x.m_z;
        (*this)[3].m_w = 1.0f;
    }
    Matrix44& operator=(const Matrix44& x)
    {
        Vec4 x0 = x.m_rows[0];
        Vec4 x1 = x.m_rows[1];
        Vec4 x2 = x.m_rows[2];
        Vec4 x3 = x.m_rows[3];
        m_rows[0] = x0;
        m_rows[1] = x1;
        m_rows[2] = x2;
        m_rows[3] = x3;
        return *this;
    }
    void SetPosition(f32 x, f32 y, f32 z)
    {
        m_rows[3].m_x = x;
        m_rows[3].m_y = y;
        m_rows[3].m_z = z;
        m_rows[3].m_w = 1.0f;
    }
    static Matrix44 MakeIdentity()
    {
        Matrix44 result;
        result.SetIdentity();
        return result;
    }
    void Serialize(Archive& archive);

    Vec4& operator[](u32 i) { return *reinterpret_cast<Vec4*>(reinterpret_cast<u8*>(this) + i * sizeof(Vec4)); }
    const Vec4& operator[](u32 i) const { return const_cast<Matrix44&>(*this)[i]; }

    Vec4 m_rows[4];
};

inline Vec4 Transform(Vec4 x, const Matrix44& m)
{
    Vec4 result;
    result.m_x = x.m_x * m.m_rows[0].m_x + x.m_y * m.m_rows[1].m_x + x.m_z * m.m_rows[2].m_x + m.m_rows[3].m_x;
    result.m_y = x.m_x * m.m_rows[0].m_y + x.m_y * m.m_rows[1].m_y + x.m_z * m.m_rows[2].m_y + m.m_rows[3].m_y;
    result.m_z = m.m_rows[0].m_z * x.m_x + m.m_rows[1].m_z * x.m_y + x.m_z * m.m_rows[2].m_z + m.m_rows[3].m_z;
    result.m_w = m.m_rows[0].m_w * x.m_x + m.m_rows[1].m_w * x.m_y + x.m_z * m.m_rows[2].m_w + m.m_rows[3].m_w;
    return result;
}
inline Vec3 GetXyz(Vec4 x)
{
    Vec3 result;
    result.m_x = x.m_x;
    result.m_y = x.m_y;
    result.m_z = x.m_z;
    return result;
}
// Moves a point
inline Vec4 Transform(const Vec3& x, const Matrix44& m)
{
    Vec4 from;
    from.m_x = x.m_x;
    from.m_y = x.m_y;
    from.m_z = x.m_z;
    return Transform(from, m);
}

void Multiply(Matrix44& result, const Matrix44& a, const Matrix44& b);
// Where the last columns are 0, 0, 0 and 1
void MultiplyTransforms(Matrix44& result, const Matrix44& a, const Matrix44& b);
// Only the first 3 rows and columns
void MultiplyRotations(Matrix44& result, const Matrix44& a, const Matrix44& b);
// Makes the axes 1 long
void Normalize(Matrix44& result, const Matrix44& x);
void InvertRotation(Matrix44& result, const Matrix44& x);
void InvertTransform(Matrix44& result, const Matrix44& x);
// Gives the identity if there is no inverse
void Invert(Matrix44& result, const Matrix44& x);

}  // namespace engine

#endif  // ENGINE_MATRIX44_H
