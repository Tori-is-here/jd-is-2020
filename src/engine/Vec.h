#ifndef ENGINE_VEC_H
#define ENGINE_VEC_H

#include "Archive.h"

namespace engine {

struct Vec2 {
    Vec2() {}
    Vec2(f32 x, f32 y) : m_x(x), m_y(y) {}

    void Serialize(Archive& archive)
    {
        archive.Serialize(m_x);
        archive.Serialize(m_y);
    }

    f32 m_x, m_y;
};

struct Vec3 {
    Vec3(f32 x, f32 y, f32 z) : m_x(x), m_y(y), m_z(z) {}

    void Serialize(Archive& archive)
    {
        archive.Serialize(m_x);
        archive.Serialize(m_y);
        archive.Serialize(m_z);
    }

    f32 m_x, m_y, m_z;
};

}  // namespace engine

#endif  // ENGINE_VEC_H
