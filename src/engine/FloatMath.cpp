#include "FloatMath.h"

#include "SinCos.h"
#include "Vec.h"

namespace engine {

const Angle Angle::c_zero(0.0f);
const Angle Angle::c_full(6.2831855f);
const Angle Angle::c_half(3.1415927f);

f32 Cos(f32 x)
{
    register f32 c5, c4, c3, c2, c1, result;
    x = Wrap(x);
    result = -2.605e-07f;
    c1 = 2.47609e-05f;
    c2 = 0.0013888397f;
    c3 = 0.04166664f;
    c4 = 0.5f;
    c5 = 1.0f;
    if (x <= 3.1415927f)
    {
        if (x <= 1.5707964f)
        {
            register f32 y = x;
            register f32 square = y * y;
            asm
            {
                fmadds result, result, square, c1
                fmsubs result, result, square, c2
                fmadds result, result, square, c3
                fmsubs result, result, square, c4
                fmadds result, result, square, c5
            }
        }
        else
        {
            register f32 y = 1.5707964f - (x - 1.5707964f);
            register f32 square = y * y;
            asm
            {
                fmadds result, result, square, c1
                fmsubs result, result, square, c2
                fmadds result, result, square, c3
                fmsubs result, result, square, c4
                fmadds result, result, square, c5
                fneg result, result
            }
        }
    }
    else if (x < 4.712389f)
    {
        register f32 y = x - 3.1415927f;
        register f32 square = y * y;
        asm
        {
            fmadds result, result, square, c1
            fmsubs result, result, square, c2
            fmadds result, result, square, c3
            fmsubs result, result, square, c4
            fmadds result, result, square, c5
            fneg result, result
        }
    }
    else
    {
        register f32 y = 1.5707964f - (x - 4.712389f);
        register f32 square = y * y;
        asm
        {
            fmadds result, result, square, c1
            fmsubs result, result, square, c2
            fmadds result, result, square, c3
            fmsubs result, result, square, c4
            fmadds result, result, square, c5
        }
    }
    return result;
}

f32 Sin(f32 x)
{
    register f32 y, square, c5, c4, c3, c2, c1, result;
    x = Wrap(x);
    result = -2.39e-08f;
    c1 = 2.7526e-06f;
    c2 = 0.000198409f;
    c3 = 0.008333332f;
    c4 = 0.16666667f;
    c5 = 1.0f;
    if (x <= 3.1415927f)
    {
        if (x <= 1.5707964f)
        {
            y = x;
            square = y * y;
            asm
            {
                fmadds result, result, square, c1
                fmsubs result, result, square, c2
                fmadds result, result, square, c3
                fmsubs result, result, square, c4
                fmadds result, result, square, c5
                fmuls result, result, y
            }
        }
        else
        {
            y = 1.5707964f - (x - 1.5707964f);
            square = y * y;
            asm
            {
                fmadds result, result, square, c1
                fmsubs result, result, square, c2
                fmadds result, result, square, c3
                fmsubs result, result, square, c4
                fmadds result, result, square, c5
                fmuls result, result, y
            }
        }
    }
    else if (x < 4.712389f)
    {
        y = x - 3.1415927f;
        square = y * y;
        asm
        {
            fmadds result, result, square, c1
            fmsubs result, result, square, c2
            fmadds result, result, square, c3
            fmsubs result, result, square, c4
            fmadds result, result, square, c5
            fmuls result, result, y
            fneg result, result
        }
    }
    else
    {
        y = 1.5707964f - (x - 4.712389f);
        square = y * y;
        asm
        {
            fmadds result, result, square, c1
            fmsubs result, result, square, c2
            fmadds result, result, square, c3
            fmsubs result, result, square, c4
            fmadds result, result, square, c5
            fmuls result, result, y
            fneg result, result
        }
    }
    return result;
}

// Both polynomials at once
const FloatPairValue c_sinCosLimits = {3.1415927f, 1.5707964f};
const FloatPairValue c_sinCos1 = {-2.39e-08f, -2.605e-07f};
const FloatPairValue c_sinCos2 = {2.7526e-06f, 2.47609e-05f};
const FloatPairValue c_sinCos3 = {0.000198409f, 0.0013888397f};
const FloatPairValue c_sinCos4 = {0.008333332f, 0.04166664f};
const FloatPairValue c_sinCos5 = {0.16666667f, 0.5f};

void SinCos(register f32& cos, register f32& sin, f32 x)
{
    register FloatPair result = GetSinCos(x);
    register FloatPair swapped;
    asm
    {
        ps_merge10 swapped, result, result
        psq_st result, 0(sin), 1, 0
        psq_st swapped, 0(cos), 1, 0
    }
}

const FloatPairValue c_sinCosFastLimits = {3.1415927f, 1.5707964f};
const FloatPairValue c_sinCosFast1 = {0.00761f, 0.03705f};
const FloatPairValue c_sinCosFast2 = {0.16605f, 0.4967f};

void SinCosFast(register f32& cos, register f32& sin, f32 x)
{
    register FloatPair result = GetSinCosFast(x);
    register FloatPair swapped;
    asm
    {
        ps_merge10 swapped, result, result
        psq_st result, 0(sin), 1, 0
        psq_st swapped, 0(cos), 1, 0
    }
}

bbool IntersectSegments(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, Vec2& point, f32* position)
{
    f32 ax = a.m_x;
    f32 ay = a.m_y;
    f32 bx = b.m_x;
    f32 by = b.m_y;
    f32 cx = c.m_x;
    f32 cy = c.m_y;
    f32 dx = d.m_x;
    f32 dy = d.m_y;
    f32 determinant = (bx - ax) * (dy - cy) - (by - ay) * (dx - cx);
    if (!determinant)
        return 0;
    determinant = 1.0f / determinant;
    f32 t = determinant * ((ay - cy) * (dx - cx) - (ax - cx) * (dy - cy));
    f32 u = determinant * ((ay - cy) * (bx - ax) - (ax - cx) * (by - ay));
    if (0.0f <= t && t <= 1.0f && 0.0f <= u && u <= 1.0f)
    {
        point.m_x = ax + t * (bx - ax);
        point.m_y = ay + t * (by - ay);
        if (position)
            *position = t;
        return 1;
    }
    return 0;
}

bbool IntersectLines(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, Vec2& point)
{
    f32 determinant = (d.m_y - c.m_y) * (b.m_x - a.m_x) - (d.m_x - c.m_x) * (b.m_y - a.m_y);
    if (0.0f == determinant)
        return 0;
    f32 inverse = 1.0f / determinant;
    f32 t = inverse * ((d.m_x - c.m_x) * (a.m_y - c.m_y) - (d.m_y - c.m_y) * (a.m_x - c.m_x));
    point = a + (b - a) * t;
    return 1;
}

bbool IntersectLines(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, f32& position)
{
    f32 determinant = (d.m_y - c.m_y) * (b.m_x - a.m_x) - (d.m_x - c.m_x) * (b.m_y - a.m_y);
    if (0.0f == determinant)
        return 0;
    position = 1.0f / determinant * ((d.m_x - c.m_x) * (a.m_y - c.m_y) - (d.m_y - c.m_y) * (a.m_x - c.m_x));
    return 1;
}

static inline s32 Floor(f32 x, f32 y)
{
    s32 result = s32(x / y);
    return x >= 0.0f ? result : result - 1;
}

static inline bbool IsOutside(f32 x) { return x <= 0.0f || x >= 6.2831855f; }

// What is left of the angle without the full turns
static inline f32 Remainder(f32 x)
{
    f32 result = x - 6.2831855f * f32(Floor(x, 6.2831855f));
    if (IsOutside(result))
        result = 0.0f;
    return result;
}

// The same angle from minus a half turn to a half turn
static inline f32 Normalize(f32 x)
{
    if (x > -3.1415927f && x < 3.1415927f)
        return x;
    if (x < 0.0f)
        x = 6.2831855f + Remainder(x);
    else if (x >= 6.2831855f)
        x = Remainder(x);
    if (x > 3.1415927f)
        x = -(6.2831855f - x);
    return x;
}

f32 GetAngleDifference(f32 from, f32 to)
{
    to = Normalize(to);
    from = Normalize(from);
    return Normalize(to - from);
}

}  // namespace engine
