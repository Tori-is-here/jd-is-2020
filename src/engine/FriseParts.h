#ifndef ENGINE_FRISE_PARTS_H
#define ENGINE_FRISE_PARTS_H

#include "Aabb.h"
#include "Mesh.h"
#include "ObjectReference.h"
#include "Path.h"
#include "Vec2Triple.h"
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
    Aabb m_bounds;
    Aabb m_localBounds;
};

struct FriseOverlayMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseOverlayMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    Aabb m_bounds;
    Aabb m_localBounds;
};

// The part that is moved by the shader
struct FriseMovingMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseMovingMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    f32 m_unkA8;
    f32 m_unkAC;
    Aabb m_bounds;
    Aabb m_localBounds;
};

// What is only needed while a frieze is made
struct FriseBuilder {
    FriseBuilder()
        : m_edgeCount(0), m_unk4(0), m_unk8(1.0f), m_unkC(1.0f), m_unk10(0.0f), m_unk14(0.0f), m_unk18(0.0f), m_unk1C(2.0f, 2.0f),
          m_unk24(0.0f), m_unk28(0.0f), m_unk2C(0.75f), m_unk30(1.0f), m_unk34_0(0), m_unk34_1(1), m_unk34_2(1), m_unk34_3(0),
          m_unk34_4(0), m_unk34_5(0), m_unk34_6(0), m_unk34_7(0), m_isLoading(0)
    {
    }

    u32 m_edgeCount;
    u32 m_unk4;
    f32 m_unk8;
    f32 m_unkC;
    f32 m_unk10;
    f32 m_unk14;
    f32 m_unk18;
    Vec2 m_unk1C;
    f32 m_unk24;
    f32 m_unk28;
    f32 m_unk2C;
    f32 m_unk30;
    u32 m_unk34_0 : 1;
    u32 m_unk34_1 : 1;
    u32 m_unk34_2 : 1;
    u32 m_unk34_3 : 1;
    u32 m_unk34_4 : 1;
    u32 m_unk34_5 : 1;
    u32 m_unk34_6 : 1;
    u32 m_unk34_7 : 1;
    bbool m_isLoading;
};

// A piece of the line while a frieze is made
struct FriseEdge {
    enum Flag {
        Flag_Hole = 1,  // nothing is there
        Flag_Unk2 = 2
    };

    u8 m_unk0[0x10];
    Vec2 m_direction;
    Vec2 m_normal;
    Vec2 m_unk20;
    Vec2 m_unk28;
    u8 m_unk30[8];
    f32 m_angle;  // to the previous edge
    u8 m_unk3C[0xC];
    u32 m_flags;
    u8 m_unk4C[8];
    f32 m_startSize;
    f32 m_endSize;
    Vec2 m_unk5C;
    Vec2 m_unk64;
    Vec2 m_unk6C;
    Vec2 m_unk74;
    u8 m_unk7C[4];
    u32 m_point;
    u8 m_unk84[8];
};
typedef Vector<FriseEdge> FriseEdges;

// Edges after each other with the same texture
struct FriseEdgeRun {
    u32 m_first;
    u32 m_count;
    s32 m_texture;
    u8 m_unkC[8];
};
typedef Vector<FriseEdgeRun> FriseEdgeRuns;

// Edges after each other that are in one collision line
struct FriseCollisionRun {
    enum Side {
        Side_First,
        Side_Second,
        Side_Joined  // the second side, in the same line as the first one
    };

    FriseCollisionRun()
        : m_run(0), m_runCount(0), m_edge(0), m_edgeCount(0), m_offset(0), m_rest(0), m_previousHeight(-1.0f),
          m_nextHeight(-1.0f), m_line(0), m_side(Side_First)
    {
    }

    u32 m_run;
    u32 m_runCount;
    u32 m_edge;
    u32 m_edgeCount;
    u32 m_offset;  // edges of the first run that are left out
    u32 m_rest;    // and of the last one
    f32 m_previousHeight;
    f32 m_nextHeight;
    u32 m_line;
    Side m_side;
};
typedef Vector<FriseCollisionRun> FriseCollisionRuns;

// The points from one index to another one, and their material
struct FriseMaterialRange {
    s32 m_first;
    s32 m_end;
    Path m_material;
};
typedef Vector<FriseMaterialRange> FriseMaterialRanges;

typedef SmallVector<Vec2, 1, 5> FrisePoints;

// One side of a fluid, between two corners
struct FluidSide {
    Vec2 m_corners[3];
    u8 m_unk18[0x23C - 0x18];
    f32 m_length;
    f32 m_height;
    f32 m_angle;
    u8 m_unk248[0x29C - 0x248];
    Aabb m_localBounds;
    Aabb m_bounds;
};

// A side as it is drawn
struct FluidLayer {
    FluidSide* m_side;
    u8 m_unk4[8];
    f32 m_depth;
    s32 m_unk10;
    u8 m_unk14[0x14];
    Vec2Triple m_transform;
    f32 m_scale;
    u8 m_unk44[0xC];
};

// A surface that moves when something touches it
class FluidSurface {
public:
    FluidSurface() : m_unk0(0), m_unk60(0), m_unk64(1.0f), m_object(NULL), m_unkB4(1) { m_unk0 = 0; }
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
    Vector<FluidLayer> m_layers;
    SmallVector<u32, 8, 5> m_unk1C;
    SmallVector<s32, 1, 5> m_unk4C;
    u32 m_unk60;
    f32 m_unk64;
    Vector<u32> m_unk68;
    SmallVector<s32, 1, 5> m_unk74[3];
    Pickable* m_object;  // it is as large as the fluid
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
