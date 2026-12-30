#ifndef ENGINE_MATRIX44_H
#define ENGINE_MATRIX44_H

#include "Vec.h"

namespace engine {

// Has no constructors, so that it is copied like plain data
struct Vec4 {
    f32& operator[](u32 i) { return *reinterpret_cast<f32*>(reinterpret_cast<u8*>(this) + i * sizeof(f32)); }

    union {
        struct {
            f32 m_x, m_y, m_z, m_w;
        };
        f32 m_values[4];
    };
};

inline Vec4 MakeVec4(f32 x, f32 y, f32 z, f32 w)
{
    Vec4 result;
    result.m_x = x;
    result.m_y = y;
    result.m_z = z;
    result.m_w = w;
    return result;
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
