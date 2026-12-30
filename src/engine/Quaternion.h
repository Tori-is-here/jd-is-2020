#ifndef ENGINE_QUATERNION_H
#define ENGINE_QUATERNION_H

#include "Matrix44.h"

namespace engine {

// The last value is not set
inline Vec4 ToVec4(const Vec3& x)
{
    Vec4 result;
    result.m_x = x.m_x;
    result.m_y = x.m_y;
    result.m_z = x.m_z;
    return result;
}

// A rotation in space
struct Quaternion {
    // The axis has a length of 1
    Quaternion(const Vec3& axis, f32 angle) { Set(ToVec4(axis), Splat(angle)); }

    // The last value of the axis is not used, and all values of the angle are the same
    Quaternion& Set(const Vec4& axis, const Vec4& angle);

    f32 m_x, m_y, m_z, m_w;
};

}  // namespace engine

#endif  // ENGINE_QUATERNION_H
