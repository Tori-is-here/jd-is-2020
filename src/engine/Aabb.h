#ifndef ENGINE_AABB_H
#define ENGINE_AABB_H

#include "Vec.h"

namespace engine {

class Serializer;

// A rectangle whose sides are parallel to the axes
class Aabb {
public:
    Aabb() {}
    explicit Aabb(const Vec2& position) : m_min(position), m_max(position) {}

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    // The rectangle around this one after a rotation
    void Rotate(const Vec2& center, f32 angle);
    void Rotate(f32 angle);

private:
    Vec2 m_min;
    Vec2 m_max;
};

// The same with a depth
class Box {
public:
    Box() : m_min(Vec3()), m_max(Vec3()) {}

    void Add(const Box& x)
    {
        SetMin(x.m_min);
        SetMax(x.m_max);
    }
    void SetMin(const Vec3& x)
    {
        Vec3 difference(m_min.m_x - x.m_x, m_min.m_y - x.m_y, m_min.m_z - x.m_z);
        m_min.m_x = Select(difference.m_x, x.m_x, m_min.m_x);
        m_min.m_y = Select(difference.m_y, x.m_y, m_min.m_y);
        m_min.m_z = Select(difference.m_z, x.m_z, m_min.m_z);
    }
    void SetMax(const Vec3& x)
    {
        Vec3 difference(m_max.m_x - x.m_x, m_max.m_y - x.m_y, m_max.m_z - x.m_z);
        m_max.m_x = Select(difference.m_x, m_max.m_x, x.m_x);
        m_max.m_y = Select(difference.m_y, m_max.m_y, x.m_y);
        m_max.m_z = Select(difference.m_z, m_max.m_z, x.m_z);
    }

private:
    Vec3 m_min;
    Vec3 m_max;
};

}  // namespace engine

#endif  // ENGINE_AABB_H
