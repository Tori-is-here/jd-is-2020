#ifndef ENGINE_TRANSFORM2_H
#define ENGINE_TRANSFORM2_H

#include "Vec.h"

namespace engine {

// Scales, rotates and moves things in the plane of the picture
struct Transform2 {
    Transform2(const Vec3& position, f32 angle, const Vec2& scale);

    static const Transform2& GetIdentity();

    Vec2 m_xAxis;
    Vec2 m_yAxis;
    Vec2 m_position;
    f32 m_depth;
};

inline Transform2::Transform2(const Vec3& position, f32 angle, const Vec2& scale)
{
    m_xAxis = Rotate(Vec2::c_right, GetDirection(angle));
    m_position = reinterpret_cast<const Vec2&>(position);
    m_depth = position.m_z;
    Vec2 yAxis(-m_xAxis.m_y, m_xAxis.m_x);
    m_xAxis = m_xAxis * scale.m_x;
    m_yAxis = yAxis * scale.m_y;
}

}  // namespace engine

#endif  // ENGINE_TRANSFORM2_H
