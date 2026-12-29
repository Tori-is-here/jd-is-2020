#include "Vec.h"

#include <float.h>

namespace engine {

const Vec3 Vec3::c_xAxis(1.0f, 0.0f, 0.0f);
const Vec3 Vec3::c_yAxis(0.0f, 1.0f, 0.0f);
const Vec3 Vec3::c_zAxis(0.0f, 0.0f, 1.0f);
const Vec3 Vec3::c_zero(0.0f, 0.0f, 0.0f);
const Vec3 Vec3::c_one(1.0f, 1.0f, 1.0f);
const Vec3 Vec3::c_up(0.0f, 1.0f, 0.0f);
const Vec3 Vec3::c_right(1.0f, 0.0f, 0.0f);
const Vec3 Vec3::c_front(0.0f, 0.0f, 1.0f);
const Vec3 Vec3::c_infinity(FLT_MAX, FLT_MAX, FLT_MAX);
const Vec3 Vec3::c_invalid(FLT_MAX, FLT_MAX, FLT_MAX);

}  // namespace engine
