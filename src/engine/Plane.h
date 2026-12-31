#ifndef ENGINE_PLANE_H
#define ENGINE_PLANE_H

#include "Aabb.h"

namespace engine {

struct Plane {
    Plane() : m_distance(0.0f) {}

    const Vec3& GetNormal() const { return m_normal; }
    f32 GetDistance() const { return m_distance; }
    // The corner of the box that is the farthest one against the normal
    Vec3 GetNearest(const Box& box) const
    {
        Vec3 nearest;
        nearest.m_x = Select(m_normal.m_x, box.GetMin().m_x, box.GetMax().m_x);
        nearest.m_y = Select(m_normal.m_y, box.GetMin().m_y, box.GetMax().m_y);
        nearest.m_z = Select(m_normal.m_z, box.GetMin().m_z, box.GetMax().m_z);
        return nearest;
    }

    // The plane through three points
    void Set(const Vec3& a, const Vec3& b, const Vec3& c);

    Vec3 m_normal;
    f32 m_distance;  // from the origin
};

}  // namespace engine

#endif  // ENGINE_PLANE_H
