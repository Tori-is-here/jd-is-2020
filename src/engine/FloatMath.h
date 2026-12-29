#ifndef ENGINE_FLOAT_MATH_H
#define ENGINE_FLOAT_MATH_H

#include "EngineTypes.h"

namespace engine {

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

// a if x isn't negative, or b
inline f32 Select(register f32 x, register f32 a, register f32 b)
{
    register f32 result;
    asm { fsel result, x, a, b }
    return result;
}

inline f32 Abs(register f32 x)
{
    register f64 result;
    asm { fabs result, x }
    return result;
}

inline f32 Sqrt(f32 x)
{
    f32 root = InverseSqrt(x) * x;
    return Select(-Abs(x), 0.0f, root);
}

}  // namespace engine

#endif  // ENGINE_FLOAT_MATH_H
