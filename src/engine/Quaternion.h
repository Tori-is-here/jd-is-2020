#ifndef ENGINE_QUATERNION_H
#define ENGINE_QUATERNION_H

#include "Vec.h"

namespace engine {

// A rotation in space
struct Quaternion {
    // The axis has a length of 1
    Quaternion(const Vec3& axis, const Angle& angle);

    f32 m_x, m_y, m_z, m_w;
};

}  // namespace engine

#endif  // ENGINE_QUATERNION_H
