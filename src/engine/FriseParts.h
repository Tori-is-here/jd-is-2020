#ifndef ENGINE_FRISE_PARTS_H
#define ENGINE_FRISE_PARTS_H

#include "Aabb.h"
#include "Mesh.h"
#include "ObjectReference.h"
#include "PolyLine.h"
#include "SmallVector.h"
#include "Vector.h"
#include "Vertex.h"

#include <stdio.h>

namespace engine {

class Serializer;

// The names are left out of this version, but each class still has a buffer
template <class T>
static const char* MakeTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

// What a frieze is made of. The real names of these classes are not known

// The lines that objects can touch
class FriseCollision {
public:
    static const char* GetTypeName() { return MakeTypeName<FriseCollision>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<PointList> m_points;
    Vector<PolyLine*> m_lines;
};

// Numbers of vertices, and the material of their triangles
struct FriseIndices {
    FriseIndices() {}

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vector<u16> m_indices;
    u32 m_material;
};

// The vertices and triangles that the meshes are made from
struct FriseGeometry {
    static const char* GetTypeName() { return MakeTypeName<FriseGeometry>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    void Clear()
    {
        m_movingIndices.clear();
        m_movingVertices.clear();
        m_stillIndices.clear();
        m_stillVertices.clear();
        m_overlayIndices.m_indices.clear();
        m_overlayVertices.clear();
    }

    Vector<FriseIndices> m_stillIndices;
    Vector<SerializedVertex> m_stillVertices;
    Vector<FriseIndices> m_movingIndices;
    Vector<SerializedVertexDetail> m_movingVertices;
    FriseIndices m_overlayIndices;
    Vector<SerializedVertexIndex> m_overlayVertices;
};

// The part that doesn't move
struct FriseStillMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseStillMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    Aabb m_localBounds;
    Aabb m_bounds;
};

struct FriseOverlayMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseOverlayMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    Aabb m_localBounds;
    Aabb m_bounds;
};

// The part that is moved by the shader
struct FriseMovingMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseMovingMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    f32 m_unkA8;
    f32 m_unkAC;
    Aabb m_localBounds;
    Aabb m_bounds;
};

// A surface that moves when something touches it
class FluidSurface {
public:
    FluidSurface() : m_unk0(0), m_unk60(0), m_unk64(1.0f), m_unkB0(0), m_unkB4(1) { m_unk0 = 0; }
    ~FluidSurface();

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);

    void Unk802A2730();
    void AddObject(ObjectReference object);
    void RemoveObject(ObjectReference object);
    void Unk802A1908(ObjectReference object, const Vec2& position, f32 radius, f32 unk1, f32 unk2, u32 unk3, u32 unk4);
    void Unk802A1BE8(ObjectReference object, const Vec2& position, u32 unk);
    void Unk802A1DDC(const Vec2& position, u32 unk1, f32 unk2, f32 unk3, f32 unk4);
    void Unk802A2C54(f32 time);
    void Unk802A5558(f32 time);
    void Unk802A602C(const u32* unk);
    void Unk802A61AC();

    u32 m_unk0;
    Vector<u32> m_unk4;
    Vector<u32> m_unk10;
    SmallVector<u32, 8, 5> m_unk1C;
    SmallVector<s32, 1, 5> m_unk4C;
    u32 m_unk60;
    f32 m_unk64;
    Vector<u32> m_unk68;
    SmallVector<s32, 1, 5> m_unk74[3];
    u32 m_unkB0;
    s32 m_unkB4;
    Vector<u32> m_unkB8;
};

class FriseFluid : public FluidSurface {
public:
    static const char* GetTypeName() { return MakeTypeName<FriseFluid>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Aabb m_localBounds;
    Aabb m_bounds;
};

}  // namespace engine

#endif  // ENGINE_FRISE_PARTS_H
