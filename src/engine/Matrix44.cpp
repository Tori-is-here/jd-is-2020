#include "Matrix44.h"

#include <math.h>

namespace engine {

void Multiply(Matrix44& result, const Matrix44& a, const Matrix44& b)
{
    f32 r00 = a.m_rows[0].m_x * b.m_rows[0].m_x + a.m_rows[0].m_y * b.m_rows[1].m_x + a.m_rows[0].m_z * b.m_rows[2].m_x + a.m_rows[0].m_w * b.m_rows[3].m_x;
    f32 r10 = a.m_rows[1].m_x * b.m_rows[0].m_x + a.m_rows[1].m_y * b.m_rows[1].m_x + a.m_rows[1].m_z * b.m_rows[2].m_x + a.m_rows[1].m_w * b.m_rows[3].m_x;
    f32 r20 = a.m_rows[2].m_x * b.m_rows[0].m_x + a.m_rows[2].m_y * b.m_rows[1].m_x + a.m_rows[2].m_z * b.m_rows[2].m_x + a.m_rows[2].m_w * b.m_rows[3].m_x;
    f32 r30 = a.m_rows[3].m_x * b.m_rows[0].m_x + a.m_rows[3].m_y * b.m_rows[1].m_x + a.m_rows[3].m_z * b.m_rows[2].m_x + a.m_rows[3].m_w * b.m_rows[3].m_x;
    f32 r01 = a.m_rows[0].m_x * b.m_rows[0].m_y + a.m_rows[0].m_y * b.m_rows[1].m_y + a.m_rows[0].m_z * b.m_rows[2].m_y + a.m_rows[0].m_w * b.m_rows[3].m_y;
    f32 r11 = a.m_rows[1].m_x * b.m_rows[0].m_y + a.m_rows[1].m_y * b.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_y + a.m_rows[1].m_w * b.m_rows[3].m_y;
    f32 r21 = a.m_rows[2].m_x * b.m_rows[0].m_y + a.m_rows[2].m_y * b.m_rows[1].m_y + a.m_rows[2].m_z * b.m_rows[2].m_y + a.m_rows[2].m_w * b.m_rows[3].m_y;
    f32 r31 = a.m_rows[3].m_x * b.m_rows[0].m_y + a.m_rows[3].m_y * b.m_rows[1].m_y + a.m_rows[3].m_z * b.m_rows[2].m_y + a.m_rows[3].m_w * b.m_rows[3].m_y;
    f32 r02 = b.m_rows[0].m_z * a.m_rows[0].m_x + b.m_rows[1].m_z * a.m_rows[0].m_y + a.m_rows[0].m_z * b.m_rows[2].m_z + a.m_rows[0].m_w * b.m_rows[3].m_z;
    f32 r12 = b.m_rows[0].m_z * a.m_rows[1].m_x + b.m_rows[1].m_z * a.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_z + a.m_rows[1].m_w * b.m_rows[3].m_z;
    f32 r22 = b.m_rows[0].m_z * a.m_rows[2].m_x + b.m_rows[1].m_z * a.m_rows[2].m_y + a.m_rows[2].m_z * b.m_rows[2].m_z + a.m_rows[2].m_w * b.m_rows[3].m_z;
    f32 r32 = b.m_rows[0].m_z * a.m_rows[3].m_x + b.m_rows[1].m_z * a.m_rows[3].m_y + a.m_rows[3].m_z * b.m_rows[2].m_z + a.m_rows[3].m_w * b.m_rows[3].m_z;
    f32 r03 = b.m_rows[0].m_w * a.m_rows[0].m_x + b.m_rows[1].m_w * a.m_rows[0].m_y + a.m_rows[0].m_z * b.m_rows[2].m_w + a.m_rows[0].m_w * b.m_rows[3].m_w;
    f32 r13 = b.m_rows[0].m_w * a.m_rows[1].m_x + b.m_rows[1].m_w * a.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_w + a.m_rows[1].m_w * b.m_rows[3].m_w;
    f32 r23 = b.m_rows[0].m_w * a.m_rows[2].m_x + b.m_rows[1].m_w * a.m_rows[2].m_y + a.m_rows[2].m_z * b.m_rows[2].m_w + a.m_rows[2].m_w * b.m_rows[3].m_w;
    f32 r33 = b.m_rows[0].m_w * a.m_rows[3].m_x + b.m_rows[1].m_w * a.m_rows[3].m_y + a.m_rows[3].m_z * b.m_rows[2].m_w + a.m_rows[3].m_w * b.m_rows[3].m_w;
    result.m_rows[0].m_x = r00;
    result.m_rows[1].m_x = r10;
    result.m_rows[2].m_x = r20;
    result.m_rows[3].m_x = r30;
    result.m_rows[0].m_y = r01;
    result.m_rows[1].m_y = r11;
    result.m_rows[2].m_y = r21;
    result.m_rows[3].m_y = r31;
    result.m_rows[0].m_z = r02;
    result.m_rows[1].m_z = r12;
    result.m_rows[2].m_z = r22;
    result.m_rows[3].m_z = r32;
    result.m_rows[0].m_w = r03;
    result.m_rows[1].m_w = r13;
    result.m_rows[2].m_w = r23;
    result.m_rows[3].m_w = r33;
}

void MultiplyTransforms(Matrix44& result, const Matrix44& a, const Matrix44& b)
{
    f32 r00 = a.m_rows[0].m_x * b.m_rows[0].m_x + a.m_rows[0].m_y * b.m_rows[1].m_x + a.m_rows[0].m_z * b.m_rows[2].m_x;
    f32 r10 = a.m_rows[1].m_x * b.m_rows[0].m_x + a.m_rows[1].m_y * b.m_rows[1].m_x + a.m_rows[1].m_z * b.m_rows[2].m_x;
    f32 r20 = a.m_rows[2].m_x * b.m_rows[0].m_x + a.m_rows[2].m_y * b.m_rows[1].m_x + a.m_rows[2].m_z * b.m_rows[2].m_x;
    f32 r30 = a.m_rows[3].m_x * b.m_rows[0].m_x + a.m_rows[3].m_y * b.m_rows[1].m_x + a.m_rows[3].m_z * b.m_rows[2].m_x + b.m_rows[3].m_x;
    f32 r01 = a.m_rows[0].m_x * b.m_rows[0].m_y + a.m_rows[0].m_y * b.m_rows[1].m_y + a.m_rows[0].m_z * b.m_rows[2].m_y;
    f32 r11 = a.m_rows[1].m_x * b.m_rows[0].m_y + a.m_rows[1].m_y * b.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_y;
    f32 r21 = a.m_rows[2].m_x * b.m_rows[0].m_y + a.m_rows[2].m_y * b.m_rows[1].m_y + a.m_rows[2].m_z * b.m_rows[2].m_y;
    f32 r31 = a.m_rows[3].m_x * b.m_rows[0].m_y + a.m_rows[3].m_y * b.m_rows[1].m_y + a.m_rows[3].m_z * b.m_rows[2].m_y + b.m_rows[3].m_y;
    f32 r02 = b.m_rows[0].m_z * a.m_rows[0].m_x + b.m_rows[1].m_z * a.m_rows[0].m_y + a.m_rows[0].m_z * b.m_rows[2].m_z;
    f32 r12 = b.m_rows[0].m_z * a.m_rows[1].m_x + b.m_rows[1].m_z * a.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_z;
    f32 r22 = b.m_rows[0].m_z * a.m_rows[2].m_x + b.m_rows[1].m_z * a.m_rows[2].m_y + a.m_rows[2].m_z * b.m_rows[2].m_z;
    f32 r32 = b.m_rows[0].m_z * a.m_rows[3].m_x + b.m_rows[1].m_z * a.m_rows[3].m_y + a.m_rows[3].m_z * b.m_rows[2].m_z + b.m_rows[3].m_z;
    result.m_rows[0].m_x = r00;
    result.m_rows[1].m_x = r10;
    result.m_rows[2].m_x = r20;
    result.m_rows[3].m_x = r30;
    result.m_rows[0].m_y = r01;
    result.m_rows[1].m_y = r11;
    result.m_rows[2].m_y = r21;
    result.m_rows[3].m_y = r31;
    result.m_rows[0].m_z = r02;
    result.m_rows[1].m_z = r12;
    result.m_rows[2].m_z = r22;
    result.m_rows[3].m_z = r32;
    result.m_rows[0].m_w = 0.0f;
    result.m_rows[1].m_w = 0.0f;
    result.m_rows[2].m_w = 0.0f;
    result.m_rows[3].m_w = 1.0f;
}

void MultiplyRotations(Matrix44& result, const Matrix44& a, const Matrix44& b)
{
    f32 r00 = a.m_rows[0].m_x * b.m_rows[0].m_x + a.m_rows[0].m_y * b.m_rows[1].m_x + a.m_rows[0].m_z * b.m_rows[2].m_x;
    f32 r10 = a.m_rows[1].m_x * b.m_rows[0].m_x + a.m_rows[1].m_y * b.m_rows[1].m_x + a.m_rows[1].m_z * b.m_rows[2].m_x;
    f32 r20 = a.m_rows[2].m_x * b.m_rows[0].m_x + a.m_rows[2].m_y * b.m_rows[1].m_x + a.m_rows[2].m_z * b.m_rows[2].m_x;
    f32 r01 = a.m_rows[0].m_x * b.m_rows[0].m_y + a.m_rows[0].m_y * b.m_rows[1].m_y + a.m_rows[0].m_z * b.m_rows[2].m_y;
    f32 r11 = a.m_rows[1].m_x * b.m_rows[0].m_y + a.m_rows[1].m_y * b.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_y;
    f32 r21 = a.m_rows[2].m_x * b.m_rows[0].m_y + a.m_rows[2].m_y * b.m_rows[1].m_y + a.m_rows[2].m_z * b.m_rows[2].m_y;
    f32 r02 = b.m_rows[0].m_z * a.m_rows[0].m_x + b.m_rows[1].m_z * a.m_rows[0].m_y + a.m_rows[0].m_z * b.m_rows[2].m_z;
    f32 r12 = b.m_rows[0].m_z * a.m_rows[1].m_x + b.m_rows[1].m_z * a.m_rows[1].m_y + a.m_rows[1].m_z * b.m_rows[2].m_z;
    f32 r22 = b.m_rows[0].m_z * a.m_rows[2].m_x + b.m_rows[1].m_z * a.m_rows[2].m_y + a.m_rows[2].m_z * b.m_rows[2].m_z;
    result.m_rows[0].m_x = r00;
    result.m_rows[0].m_y = r01;
    result.m_rows[0].m_z = r02;
    result.m_rows[1].m_x = r10;
    result.m_rows[1].m_y = r11;
    result.m_rows[1].m_z = r12;
    result.m_rows[2].m_x = r20;
    result.m_rows[2].m_y = r21;
    result.m_rows[2].m_z = r22;
}

void Normalize(Matrix44& result, const Matrix44& x)
{
    for (int i = 0; i < 3; ++i)
    {
        const Vec4& row = x.m_rows[i];
        f32 scale = 1.0f / f32(sqrt(row.m_x * row.m_x + row.m_y * row.m_y + row.m_z * row.m_z));
        result.m_rows[i].m_x = scale * x.m_rows[i].m_x;
        result.m_rows[i].m_y = scale * row.m_y;
        result.m_rows[i].m_z = scale * row.m_z;
        result.m_rows[i].m_w = scale * row.m_w;
    }
    result.m_rows[3].m_x = x.m_rows[3].m_x;
    result.m_rows[3].m_y = x.m_rows[3].m_y;
    result.m_rows[3].m_z = x.m_rows[3].m_z;
    result.m_rows[3].m_w = x.m_rows[3].m_w;
}

static inline Vec4 Splat(f32 x)
{
    Vec4 result;
    result.m_x = x;
    result.m_y = x;
    result.m_z = x;
    result.m_w = x;
    return result;
}

void InvertRotation(Matrix44& result, const Matrix44& x)
{
    f32 r00 = x.m_rows[2].m_z * x.m_rows[1].m_y - x.m_rows[1].m_z * x.m_rows[2].m_y;
    f32 r10 = x.m_rows[1].m_z * x.m_rows[2].m_x - x.m_rows[2].m_z * x.m_rows[1].m_x;
    f32 r20 = x.m_rows[1].m_x * x.m_rows[2].m_y - x.m_rows[2].m_x * x.m_rows[1].m_y;
    Vec4 determinant = Splat(x.m_rows[0].m_x * r00 + x.m_rows[0].m_y * r10 + x.m_rows[0].m_z * r20);
    f32 r01 = x.m_rows[0].m_z * x.m_rows[2].m_y - x.m_rows[2].m_z * x.m_rows[0].m_y;
    f32 r11 = x.m_rows[2].m_z * x.m_rows[0].m_x - x.m_rows[0].m_z * x.m_rows[2].m_x;
    f32 r21 = x.m_rows[0].m_y * x.m_rows[2].m_x - x.m_rows[2].m_y * x.m_rows[0].m_x;
    f32 r02 = x.m_rows[1].m_z * x.m_rows[0].m_y - x.m_rows[0].m_z * x.m_rows[1].m_y;
    f32 r12 = x.m_rows[0].m_z * x.m_rows[1].m_x - x.m_rows[1].m_z * x.m_rows[0].m_x;
    f32 r22 = x.m_rows[0].m_x * x.m_rows[1].m_y - x.m_rows[1].m_x * x.m_rows[0].m_y;
    f32 scale = 1.0f / determinant.m_x;
    result.m_rows[0].m_x = scale * r00;
    result.m_rows[1].m_x = scale * r10;
    result.m_rows[2].m_x = scale * r20;
    result.m_rows[0].m_y = scale * r01;
    result.m_rows[1].m_y = scale * r11;
    result.m_rows[2].m_y = scale * r21;
    result.m_rows[0].m_z = scale * r02;
    result.m_rows[1].m_z = scale * r12;
    result.m_rows[2].m_z = scale * r22;
    result.m_rows[0].m_w = 0.0f;
    result.m_rows[1].m_w = 0.0f;
    result.m_rows[2].m_w = 0.0f;
}

static inline Vec4 Rotate(const Vec4& x, const Matrix44& m)
{
    Vec4 result;
    result.m_x = x.m_x * m.m_rows[0].m_x + x.m_y * m.m_rows[1].m_x + x.m_z * m.m_rows[2].m_x;
    result.m_y = x.m_x * m.m_rows[0].m_y + x.m_y * m.m_rows[1].m_y + x.m_z * m.m_rows[2].m_y;
    result.m_z = m.m_rows[0].m_z * x.m_x + m.m_rows[1].m_z * x.m_y + x.m_z * m.m_rows[2].m_z;
    return result;
}

void InvertTransform(Matrix44& result, const Matrix44& x)
{
    InvertRotation(result, x);
    Vec4 translation = -x.m_rows[3];
    Vec4 row = Rotate(translation, result);
    result.m_rows[3] = row;
    result.m_rows[3].m_w = 1.0f;
}

static inline f32 Det2(f32 a1, f32 a2, f32 b1, f32 b2)
{
    return a1 * b2 - a2 * b1;
}

static inline f32 Det3(f32 a1, f32 a2, f32 a3, f32 b1, f32 b2, f32 b3, f32 c1, f32 c2, f32 c3)
{
    return a1 * Det2(b2, b3, c2, c3) - b1 * Det2(a2, a3, c2, c3) + c1 * Det2(a2, a3, b2, b3);
}

void Invert(Matrix44& result, const Matrix44& x)
{
    Matrix44 m;
    m.m_rows[0].m_x = x.m_rows[0].m_x;
    m.m_rows[0].m_y = x.m_rows[0].m_y;
    m.m_rows[0].m_z = x.m_rows[0].m_z;
    m.m_rows[0].m_w = x.m_rows[0].m_w;
    m.m_rows[1].m_x = x.m_rows[1].m_x;
    m.m_rows[1].m_y = x.m_rows[1].m_y;
    m.m_rows[1].m_z = x.m_rows[1].m_z;
    m.m_rows[1].m_w = x.m_rows[1].m_w;
    m.m_rows[2].m_x = x.m_rows[2].m_x;
    m.m_rows[2].m_y = x.m_rows[2].m_y;
    m.m_rows[2].m_z = x.m_rows[2].m_z;
    m.m_rows[2].m_w = x.m_rows[2].m_w;
    m.m_rows[3].m_x = x.m_rows[3].m_x;
    m.m_rows[3].m_y = x.m_rows[3].m_y;
    m.m_rows[3].m_z = x.m_rows[3].m_z;
    m.m_rows[3].m_w = x.m_rows[3].m_w;
    f32 determinant = m.m_rows[0].m_x * Det3(m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[2].m_w, m.m_rows[3].m_y, m.m_rows[3].m_z, m.m_rows[3].m_w) - m.m_rows[1].m_x * Det3(m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[2].m_w, m.m_rows[3].m_y, m.m_rows[3].m_z, m.m_rows[3].m_w) + m.m_rows[2].m_x * Det3(m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[3].m_y, m.m_rows[3].m_z, m.m_rows[3].m_w) - m.m_rows[3].m_x * Det3(m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[2].m_w);
    if (0.0f == determinant)
    {
        result.SetIdentity();
    }
    else
    {
        f32 scale = 1.0f / determinant;
        Matrix44 inverse;
        inverse.m_rows[0].m_x = scale * Det3(m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[2].m_w, m.m_rows[3].m_y, m.m_rows[3].m_z, m.m_rows[3].m_w);
        inverse.m_rows[0].m_y = -scale * Det3(m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[2].m_w, m.m_rows[3].m_y, m.m_rows[3].m_z, m.m_rows[3].m_w);
        inverse.m_rows[0].m_z = scale * Det3(m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[3].m_y, m.m_rows[3].m_z, m.m_rows[3].m_w);
        inverse.m_rows[0].m_w = -scale * Det3(m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[2].m_w);
        inverse.m_rows[1].m_x = -scale * Det3(m.m_rows[1].m_x, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[2].m_x, m.m_rows[2].m_z, m.m_rows[2].m_w, m.m_rows[3].m_x, m.m_rows[3].m_z, m.m_rows[3].m_w);
        inverse.m_rows[1].m_y = scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[2].m_x, m.m_rows[2].m_z, m.m_rows[2].m_w, m.m_rows[3].m_x, m.m_rows[3].m_z, m.m_rows[3].m_w);
        inverse.m_rows[1].m_z = -scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[1].m_x, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[3].m_x, m.m_rows[3].m_z, m.m_rows[3].m_w);
        inverse.m_rows[1].m_w = scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_z, m.m_rows[0].m_w, m.m_rows[1].m_x, m.m_rows[1].m_z, m.m_rows[1].m_w, m.m_rows[2].m_x, m.m_rows[2].m_z, m.m_rows[2].m_w);
        inverse.m_rows[2].m_x = scale * Det3(m.m_rows[1].m_x, m.m_rows[1].m_y, m.m_rows[1].m_w, m.m_rows[2].m_x, m.m_rows[2].m_y, m.m_rows[2].m_w, m.m_rows[3].m_x, m.m_rows[3].m_y, m.m_rows[3].m_w);
        inverse.m_rows[2].m_y = -scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_y, m.m_rows[0].m_w, m.m_rows[2].m_x, m.m_rows[2].m_y, m.m_rows[2].m_w, m.m_rows[3].m_x, m.m_rows[3].m_y, m.m_rows[3].m_w);
        inverse.m_rows[2].m_z = scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_y, m.m_rows[0].m_w, m.m_rows[1].m_x, m.m_rows[1].m_y, m.m_rows[1].m_w, m.m_rows[3].m_x, m.m_rows[3].m_y, m.m_rows[3].m_w);
        inverse.m_rows[2].m_w = -scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_y, m.m_rows[0].m_w, m.m_rows[1].m_x, m.m_rows[1].m_y, m.m_rows[1].m_w, m.m_rows[2].m_x, m.m_rows[2].m_y, m.m_rows[2].m_w);
        inverse.m_rows[3].m_x = -scale * Det3(m.m_rows[1].m_x, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[2].m_x, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[3].m_x, m.m_rows[3].m_y, m.m_rows[3].m_z);
        inverse.m_rows[3].m_y = scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[2].m_x, m.m_rows[2].m_y, m.m_rows[2].m_z, m.m_rows[3].m_x, m.m_rows[3].m_y, m.m_rows[3].m_z);
        inverse.m_rows[3].m_z = -scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[1].m_x, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[3].m_x, m.m_rows[3].m_y, m.m_rows[3].m_z);
        inverse.m_rows[3].m_w = scale * Det3(m.m_rows[0].m_x, m.m_rows[0].m_y, m.m_rows[0].m_z, m.m_rows[1].m_x, m.m_rows[1].m_y, m.m_rows[1].m_z, m.m_rows[2].m_x, m.m_rows[2].m_y, m.m_rows[2].m_z);
        result = inverse;
    }
}

void Matrix44::Serialize(Archive& archive)
{
    for (int i = 0; i < 4; ++i)
    {
        Vec4 row;
        if (!archive.IsReading())
        {
            row.m_x = (*this)[i].m_x;
            row.m_y = (*this)[i].m_y;
            row.m_z = (*this)[i].m_z;
            row.m_w = (*this)[i].m_w;
        }
        for (int j = 0; j < 4; ++j)
            archive.Serialize(row[j]);
        if (archive.IsReading())
            (*this)[i] = MakeVec4(row.m_x, row.m_y, row.m_z, row.m_w);
    }
}

}  // namespace engine
