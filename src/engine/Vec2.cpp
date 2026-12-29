#include "Vec.h"

#include "SinCos.h"

#include <float.h>

namespace engine {

const Vec2 Vec2::c_xAxis(1.0f, 0.0f);
const Vec2 Vec2::c_yAxis(0.0f, 1.0f);
const Vec2 Vec2::c_zero(0.0f, 0.0f);
const Vec2 Vec2::c_up(0.0f, 1.0f);
const Vec2 Vec2::c_right(1.0f, 0.0f);
const Vec2 Vec2::c_one(1.0f, 1.0f);
const Vec2 Vec2::c_infinity(FLT_MAX, FLT_MAX);

Vec2 GetDirection(f32 angle)
{
    return Swap(GetSinCos(angle));
}

Vec2 GetDirectionFast(f32 angle)
{
    return Swap(GetSinCosFast(angle));
}

}  // namespace engine
