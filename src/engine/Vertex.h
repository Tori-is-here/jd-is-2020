#ifndef ENGINE_VERTEX_H
#define ENGINE_VERTEX_H

#include "Color.h"
#include "Matrix44.h"
#include "Vec.h"

namespace engine {

class Serializer;

// The vertices of the files with meshes. The names are guesses
struct SerializedVertex {
    static const char* GetTypeName();
    SerializedVertex() {}
    SerializedVertex(const SerializedVertex& x)
    {
        m_position.m_x = x.m_position.m_x;
        m_position.m_y = x.m_position.m_y;
        m_position.m_z = x.m_position.m_z;
        m_color = x.m_color;
        m_texturePosition = x.m_texturePosition;
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec3 m_position;
    ColorInteger m_color;
    Vec2 m_texturePosition;
};

struct SerializedVertexIndex {
    static const char* GetTypeName();
    SerializedVertexIndex() {}
    SerializedVertexIndex(const SerializedVertexIndex& x)
    {
        m_position.m_x = x.m_position.m_x;
        m_position.m_y = x.m_position.m_y;
        m_position.m_z = x.m_position.m_z;
        m_color = x.m_color;
        m_index = x.m_index;
        m_texturePosition = x.m_texturePosition;
    }

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec3 m_position;
    ColorInteger m_color;
    u32 m_index;
    Vec2 m_texturePosition;
};

// Four numbers with members of their own
struct SerializedVec4 {
    SerializedVec4() : m_x(0.0f), m_y(0.0f), m_z(0.0f), m_w(0.0f) {}

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);

    f32 m_x, m_y, m_z, m_w;
};

struct SerializedVertexDetail {
    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec3 m_position;
    ColorInteger m_color;
    Vec2 m_texturePosition;
    SerializedVec4 m_unk18;
    SerializedVec4 m_unk28;
    Vec2 m_unk38;
};

}  // namespace engine

#endif  // ENGINE_VERTEX_H
