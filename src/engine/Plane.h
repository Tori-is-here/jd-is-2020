#ifndef ENGINE_PLANE_H
#define ENGINE_PLANE_H

#include "Vec.h"

namespace engine {

struct Plane {
    // The plane through three points
    void Set(const Vec3& a, const Vec3& b, const Vec3& c);

    Vec3 m_normal;
    f32 m_distance;  // from the origin
};

}  // namespace engine

#endif  // ENGINE_PLANE_H
