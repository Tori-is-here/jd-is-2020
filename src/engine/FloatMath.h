#ifndef ENGINE_FLOAT_MATH_H
#define ENGINE_FLOAT_MATH_H

#include "EngineTypes.h"

namespace engine {

typedef __vec2x32float__ FloatPair;  // two numbers in one register

struct Vec2;

struct Angle {
    Angle() : m_radians(0.0f) {}
    explicit Angle(f32 radians) : m_radians(radians) {}

    static const Angle c_zero;
    static const Angle c_full;
    static const Angle c_half;

    f32 m_radians;
};

// These take radians
f32 Cos(f32 x);
f32 Sin(f32 x);
f32 Floor(f32 x);
void SinCos(f32& cos, f32& sin, f32 x);
void SinCosFast(f32& cos, f32& sin, f32 x);  // less exact
// From minus a half turn to a half turn
f32 GetAngleDifference(f32 from, f32 to);

// Where the line from a to b crosses the one from c to d, unless they are
// parallel. A position is relative to a and b
bbool IntersectSegments(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, Vec2& point, f32* position);
bbool IntersectLines(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, Vec2& point);
bbool IntersectLines(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d, f32& position);

inline f32 InverseSqrt(register f32 x)
{
    register f32 half = 0.5f;
    register f32 three = 3.0f;
    register f32 square, estimate;
    asm
    {
        frsqrte estimate, x
        fmuls square, estimate, estimate
        fmuls estimate, estimate, half
        fnmsubs square, square, x, three
        fmuls estimate, square, estimate
    }
    return estimate;
}

// The same, with other registers
inline f32 ReciprocalSqrt(register f32 x)
{
    register f32 estimate, square, scaled, result;
    register f32 half = 0.5f;
    register f32 three = 3.0f;
    asm
    {
        frsqrte estimate, x
        fmuls square, estimate, estimate
        fmuls scaled, estimate, half
        fnmsubs square, square, x, three
        fmuls result, square, scaled
    }
    return result;
}

// a if x isn't negative, or b
inline f32 Select(register f32 x, register f32 a, register f32 b)
{
    register f32 result;
    asm { fsel result, x, a, b }
    return result;
}

// The larger, or smaller, of two numbers
inline f32 Max(f32 a, f32 b) { return Select(a - b, a, b); }
inline f32 Min(f32 a, f32 b) { return Select(a - b, b, a); }

// The value from low to high that is nearest to x
inline f32 Clamp(f32 x, const f32& low, const f32& high) { return Min(Max(x, low), high); }

// x, or low if it is larger
inline f32 LimitBelow(f32 x, const f32& low) { return Max(x, low); }
// x, or high if it is smaller
inline f32 LimitAbove(f32 x, const f32& high) { return Min(x, high); }

inline f32 ToDegrees(Angle x)
{
    f32 radians = x.m_radians;
    return 57.29578f * radians;
}
inline Angle FromDegrees(f32 x) { return Angle(0.017453292f * x); }

// a at 0, b at 1
inline f32 Mix(f32 a, f32 b, f32 position) { return position * (b - a) + a; }

inline f32 Abs(register f32 x)
{
    register f64 result;
    asm { fabs result, x }
    return result;
}

inline f32 AbsSingle(register f32 x)
{
    register f32 result;
    asm { fabs result, x }
    return result;
}

inline f32 Sqrt(f32 x)
{
    f32 root = InverseSqrt(x) * x;
    return Select(-Abs(x), 0.0f, root);
}

// The same as Sqrt, with other registers
inline f32 SquareRoot(f32 x)
{
    f32 inverse = ReciprocalSqrt(x);
    f32 negative = -Abs(x);
    f32 root = x * inverse;
    return Select(negative, 0.0f, root);
}

// The same angle from 0 to a full turn, for angles that aren't too negative
// What is left after whole lengths
inline f32 Modulo(f32 x, f32 length)
{
    s32 count = s32(x / length);
    count = x >= 0.0f ? count : count - 1;
    f32 rest = x - length * f32(count);
    bbool isOutside = rest <= 0.0f || rest >= length;
    return isOutside ? 0.0f : rest;
}

inline f32 Wrap(f32 x)
{
    f32 turns = x * 0.15915494f;
    turns = Select(turns, turns, turns - 1.0f);
    return x - 6.2831855f * f32(s32(turns));
}

}  // namespace engine

#endif  // ENGINE_FLOAT_MATH_H
