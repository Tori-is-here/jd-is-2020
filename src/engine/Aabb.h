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

}  // namespace engine

#endif  // ENGINE_AABB_H
