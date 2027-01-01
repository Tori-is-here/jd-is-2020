#ifndef ENGINE_FRISE_PARTS_H
#define ENGINE_FRISE_PARTS_H

#include "Aabb.h"
#include "FixedArray.h"
#include "FluidConfig.h"
#include "Material.h"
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

class Frise;
class FriseConfig;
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

    static const char* GetTypeName() { return MakeTypeName<FriseIndices>(); }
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
struct FriseMovingMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseMovingMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    Aabb m_bounds;
    Aabb m_localBounds;
};

struct FriseStillMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseStillMesh>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Mesh m_mesh;
    Aabb m_bounds;
    Aabb m_localBounds;
};

// The part that is moved by the shader
struct FriseOverlayMesh {
    static const char* GetTypeName() { return MakeTypeName<FriseOverlayMesh>(); }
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

// A piece of the line while a frieze is made. It has a low and a high side, and
// both are as far apart as the picture is high
struct FriseEdge {
    enum Flag {
        Flag_Hole = 1,  // nothing is there
        Flag_Unk2 = 2
    };

    FriseEdge()
        : m_position(Vec2::c_zero), m_vector(Vec2::c_zero), m_direction(Vec2::c_zero), m_normal(Vec2::c_zero),
          m_high(Vec2::c_zero), m_low(Vec2::c_zero), m_bend(Vec2::c_zero), m_angle(0.0f), m_length(0.0f), m_from(0.0f),
          m_unk44(0.0f), m_flags(0), m_scale(1.0f), m_pointScale(1.0f), m_startSize(1.0f), m_endSize(1.0f), m_to(1.0f),
          m_point(0), m_unk84_0(0), m_isCut(0), m_isUsed(1)
    {
        m_startLow = m_startHigh = m_endLow = m_endHigh = Vec2::c_zero;
    }
    FriseEdge(const FriseEdge& x) { *this = x; }

    Vec2 m_position;
    Vec2 m_vector;     // to the next edge
    Vec2 m_direction;  // the same with a length of 1
    Vec2 m_normal;
    Vec2 m_high;  // where it meets the previous edge
    Vec2 m_low;
    Vec2 m_bend;    // the direction from there, in the middle of both normals
    f32 m_angle;    // to the previous edge
    f32 m_length;   // without the parts in the bends
    f32 m_from;     // where the bend at the start ends, from 0 to 1
    f32 m_unk44;
    u32 m_flags;
    f32 m_scale;
    f32 m_pointScale;
    f32 m_startSize;
    f32 m_endSize;
    Vec2 m_startLow;
    Vec2 m_startHigh;
    Vec2 m_endLow;
    Vec2 m_endHigh;
    f32 m_to;  // where the bend at the end starts
    u32 m_point;
    u32 m_unk84_0 : 1;
    u32 m_isCut : 1;  // there is only a bend left
    bbool m_isUsed;
};
typedef Vector<FriseEdge> FriseEdges;

inline bbool IsNearTo(f32 a, f32 b, f32 tolerance)
{
    f32 difference = a - b;
    return AbsSingle(difference) <= tolerance;
}

// If the length is 1
inline bbool IsUnit(const Vec2& x) { return IsNearTo(GetSquaredLength(x), 1.0f, 0.00001f); }

// Where a position is in a picture that fills an area
struct FillTransform {
    FillTransform() : m_cos(0.0f), m_sin(0.0f), m_scale(0.0f, 0.0f) {}

    void Set(f32 angle, const Vec2& size)
    {
        SinCos(m_cos, m_sin, angle);
        m_scale.m_x = size.m_x;
        m_scale.m_y = size.m_y;
        if (0.0f != m_scale.m_x)
            m_scale.m_x = 1.0f / m_scale.m_x;
        if (0.0f != m_scale.m_y)
            m_scale.m_y = 1.0f / m_scale.m_y;
    }

    void Apply(Vec2& result, const Vec2& position, const Vec2& offset) const
    {
        result.m_x = m_cos * position.m_x - m_sin * position.m_y;
        result.m_y = -m_sin * position.m_x - m_cos * position.m_y;
        result.m_x += offset.m_x;
        result.m_y -= offset.m_y;
        result.m_x *= m_scale.m_x;
        result.m_y *= m_scale.m_y;
    }

    f32 m_cos;
    f32 m_sin;
    Vec2 m_scale;
};

// Edges after each other with the same texture
struct FriseEdgeRun {
    FriseEdgeRun() : m_first(0), m_count(0), m_texture(-1), m_side(0), m_unk10(1.0f) {}

    u32 m_first;
    u32 m_count;
    s32 m_texture;
    u32 m_side;
    f32 m_unk10;
};
typedef Vector<FriseEdgeRun> FriseEdgeRuns;

// For the triangles between two edges. The corner is at the inner side of the
// bend, and the other vertices are at the outer side
struct FriseBend {
    FriseBend()
        : m_next(NULL), m_edge(NULL), m_run(NULL), m_config(NULL), m_high(NULL), m_low(NULL), m_direction(NULL),
          m_lowTexture(NULL), m_highTexture(NULL), m_highRest(NULL), m_lowRest(NULL), m_corner(NULL), m_outer(NULL),
          m_texture(NULL), m_rest(NULL), m_depth(0.0f), m_color(0), m_from(Vec2::c_zero), m_to(Vec2::c_zero),
          m_center(Vec2::c_zero), m_tip(Vec2::c_zero), m_index(NULL)
    {
    }

    const FriseEdge* m_next;
    const FriseEdge* m_edge;
    const FriseEdgeRun* m_run;
    FriseConfig* m_config;
    u16* m_high;  // the last vertices of both sides
    u16* m_low;
    f32* m_direction;
    Vec2* m_lowTexture;
    Vec2* m_highTexture;
    f32* m_highRest;
    f32* m_lowRest;
    u16* m_corner;  // these are one of those
    u16* m_outer;
    Vec2* m_texture;
    f32* m_rest;
    f32 m_depth;
    u32 m_color;
    Vec2 m_from;
    Vec2 m_to;
    Vec2 m_center;
    Vec2 m_tip;  // where both sides would meet
    u32* m_index;  // of the next edge in the run
};

// For friezes that look different at each side of a shape
enum { FriseSide_Count = 4 };

struct FriseSideRange {
    FriseSideRange(f32 from, f32 to, u32 side) : m_from(from), m_to(to), m_side(side) {}

    f32 m_from;
    f32 m_to;
    u32 m_side;
};

struct FriseBendTexture {
    Vec2 m_corner0;
    Vec2 m_corner1;
    Vec2 m_corner2;
    Vec2 m_corner3;
    Vec2 m_repeat;  // how far each bend moves in the picture, and where the next one is
};

struct FriseSideTexture {
    FriseSideTexture(f32 start, f32 end, f32 direction,
        const Vec2& left0, const Vec2& left1, const Vec2& left2, const Vec2& left3, const Vec2& leftRepeat,
        const Vec2& right0, const Vec2& right1, const Vec2& right2, const Vec2& right3, const Vec2& rightRepeat)
        : m_start(start), m_end(end), m_direction(direction)
    {
        m_left.m_corner0 = left0;
        m_left.m_corner1 = left1;
        m_left.m_corner2 = left2;
        m_left.m_corner3 = left3;
        m_left.m_repeat = leftRepeat;
        m_right.m_corner0 = right0;
        m_right.m_corner1 = right1;
        m_right.m_corner2 = right2;
        m_right.m_corner3 = right3;
        m_right.m_repeat = rightRepeat;
    }

    f32 m_start;
    f32 m_end;
    f32 m_direction;
    FriseBendTexture m_left;
    FriseBendTexture m_right;
};

// One whose bends look the same in both directions
struct FriseWideSideTexture {
    FriseWideSideTexture(f32 start, f32 end, const Vec2& corner0, const Vec2& corner1, const Vec2& corner2, const Vec2& corner3, const Vec2& repeat)
        : m_start(start), m_end(end)
    {
        m_bend.m_corner0 = corner0;
        m_bend.m_corner1 = corner1;
        m_bend.m_corner2 = corner2;
        m_bend.m_corner3 = corner3;
        m_bend.m_repeat = repeat;
    }

    f32 m_start;
    f32 m_end;
    FriseBendTexture m_bend;
};

// One that also has pictures for the ends of a line. In each, the corners are
// those of a quad
struct FriseFullSideTexture {
    FriseFullSideTexture(f32 start, f32 end, f32 direction,
        const Vec2& left0, const Vec2& left1, const Vec2& left2, const Vec2& left3,
        const Vec2& right0, const Vec2& right1, const Vec2& right2, const Vec2& right3,
        const Vec2& start0, const Vec2& start1, const Vec2& start2, const Vec2& start3,
        const Vec2& end0, const Vec2& end1, const Vec2& end2, const Vec2& end3,
        const Vec2& ownStart0, const Vec2& ownStart1, const Vec2& ownStart2, const Vec2& ownStart3,
        const Vec2& ownEnd0, const Vec2& ownEnd1, const Vec2& ownEnd2, const Vec2& ownEnd3)
        : m_start(start), m_end(end), m_direction(direction)
    {
        m_left[0] = left0;
        m_left[1] = left1;
        m_left[2] = left2;
        m_left[3] = left3;
        m_right[0] = right0;
        m_right[1] = right1;
        m_right[2] = right2;
        m_right[3] = right3;
        m_startPositions[0] = start0;
        m_startPositions[1] = start1;
        m_startPositions[2] = start2;
        m_startPositions[3] = start3;
        m_endPositions[0] = end0;
        m_endPositions[1] = end1;
        m_endPositions[2] = end2;
        m_endPositions[3] = end3;
        m_ownStart[0] = ownStart0;
        m_ownStart[1] = ownStart1;
        m_ownStart[2] = ownStart2;
        m_ownStart[3] = ownStart3;
        m_ownEnd[0] = ownEnd0;
        m_ownEnd[1] = ownEnd1;
        m_ownEnd[2] = ownEnd2;
        m_ownEnd[3] = ownEnd3;
    }

    f32 m_start;
    f32 m_end;
    f32 m_direction;
    Vec2 m_left[4];
    Vec2 m_right[4];
    Vec2 m_startPositions[4];
    Vec2 m_endPositions[4];
    // For the texture that only the ends have
    Vec2 m_ownStart[4];
    Vec2 m_ownEnd[4];
};

// One with a picture that lies over a joint
struct FriseJointTexture {
    FriseJointTexture(f32 start, f32 end, f32 direction,
        const Vec2& joint0, const Vec2& joint1, const Vec2& joint2, const Vec2& joint3,
        const Vec2& lineStart0, const Vec2& lineStart1, const Vec2& lineStart2, const Vec2& lineStart3,
        const Vec2& lineEnd0, const Vec2& lineEnd1, const Vec2& lineEnd2, const Vec2& lineEnd3,
        const Vec2& jointStart0, const Vec2& jointStart1, const Vec2& jointStart2, const Vec2& jointStart3,
        const Vec2& jointEnd0, const Vec2& jointEnd1, const Vec2& jointEnd2, const Vec2& jointEnd3)
        : m_start(start), m_end(end), m_direction(direction)
    {
        m_joint[0] = joint0;
        m_joint[1] = joint1;
        m_joint[2] = joint2;
        m_joint[3] = joint3;
        m_lineStart[0] = lineStart0;
        m_lineStart[1] = lineStart1;
        m_lineStart[2] = lineStart2;
        m_lineStart[3] = lineStart3;
        m_lineEnd[0] = lineEnd0;
        m_lineEnd[1] = lineEnd1;
        m_lineEnd[2] = lineEnd2;
        m_lineEnd[3] = lineEnd3;
        m_jointStart[0] = jointStart0;
        m_jointStart[1] = jointStart1;
        m_jointStart[2] = jointStart2;
        m_jointStart[3] = jointStart3;
        m_jointEnd[0] = jointEnd0;
        m_jointEnd[1] = jointEnd1;
        m_jointEnd[2] = jointEnd2;
        m_jointEnd[3] = jointEnd3;
    }

    f32 m_start;
    f32 m_end;
    f32 m_direction;
    Vec2 m_joint[4];
    Vec2 m_lineStart[4];
    Vec2 m_lineEnd[4];
    // Beside the joint
    Vec2 m_jointStart[4];
    Vec2 m_jointEnd[4];
};

// Where the triangles at a corner are in the texture
struct FriseCornerTexture {
    FriseCornerTexture(const Vec2& corner, const Vec2& from, const Vec2& to) : m_corner(corner), m_from(from), m_to(to) {}

    Vec2 m_corner;
    Vec2 m_from;
    Vec2 m_to;
};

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

// Something that belongs to a side of a fluid, and the points that were made for it
struct FluidLine {
    FluidLine() : m_index(-1), m_first(0), m_last(0), m_unkC(0)
    {
        m_unk10 = Vec2::c_zero;
        m_unk18 = Vec2::c_zero;
        m_unk20 = Vec2::c_zero;
        m_unk28 = Vec2::c_zero;
    }

    static const char* GetTypeName() { return NULL; }
    void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    void SerializeMembers(Serializer& serializer, u32 flags)
    {
        serializer.SerializeS32(NULL, m_index);
        serializer.SerializeS32(NULL, m_first);
        serializer.SerializeS32(NULL, m_last);
        serializer.SerializeVec2(NULL, m_unk10);
        serializer.SerializeVec2(NULL, m_unk18);
        serializer.SerializeVec2(NULL, m_unk20);
        serializer.SerializeS32(NULL, m_unkC);
        serializer.SerializeVec2(NULL, m_unk28);
    }

    s32 m_index;
    s32 m_first;
    s32 m_last;
    s32 m_unkC;
    Vec2 m_unk10;
    Vec2 m_unk18;
    Vec2 m_unk20;
    Vec2 m_unk28;
};

struct FluidLayerConfig;

// Four numbers for the graphics chip
struct FluidVector {
    FluidVector() : m_x(0.0f), m_y(0.0f), m_z(0.0f), m_w(0.0f) {}

    f32 m_x, m_y, m_z, m_w;
};

// What is drawn of a layer
struct FluidPatch {
    static const u32 c_maxPoints = 132;

    FluidPatch()
        : m_material(NULL), m_pointCount(0), m_vectorCount(0), m_startScale(1.0f), m_endScale(1.0f), m_lastPoint(0.0f)
    {
        m_matrix.SetIdentity();
    }

    Vec2* GetTexturePositions() { return reinterpret_cast<Vec2*>(&m_startTexturePositions); }

    const Material* m_material;
    FluidVector m_points[c_maxPoints / 2];  // two in each
    Color m_colors[12];
    FluidVector m_startTexturePositions;  // two in each
    FluidVector m_endTexturePositions;
    s32 m_pointCount;
    s32 m_vectorCount;
    Matrix44 m_matrix;
    f32 m_startScale;
    f32 m_endScale;
    f32 m_lastPoint;
};

// Draws patches of a grid that the graphics adapter has
class FluidPrimitive : public Primitive {
public:
    FluidPrimitive() : Primitive(0) {}

    virtual void Draw(const RenderContext& context, GfxAdapter& gfx);

    Vector<FluidPatch> m_patches;
    s32 m_texture;
    f32 m_depth;
    Color m_unk44;
    Aabb m_bounds;
};

// Makes waves of its own
class FluidWaveMaker {
public:
    // The position is along its direction
    virtual f32 GetHeight(f32 position, bbool& replaces, f32& weight, u32& unk1, u32& unk2) = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual ~FluidWaveMaker();

    u32 m_unk4[4];
    s32 m_referenceCount;
    u32 m_unk18;
    Vec2 m_direction;
};

// An object in a fluid that makes waves where it moves
struct FluidMover {
    FluidMover() : m_position(Vec2::c_zero), m_strength(0.0f), m_direction(0.0f), m_radius(1.0f), m_scale(1.0f), m_unk1C(0) {}

    ObjectReference m_object;
    Vec2 m_position;
    f32 m_strength;
    f32 m_direction;
    f32 m_radius;
    f32 m_scale;
    u32 m_unk1C;  // whether it is asked for its position
};

// A part of a fluid without a gap. It has four corners: low and high at its
// start, and the same at its end
struct FluidSide {
    enum Flag {
        Flag_Unk1 = 1,
        Flag_Unk2 = 2,
        Flag_Solid = 4
    };

    FluidSide()
        : m_unk16C(Vec2::c_zero), m_unk174(8), m_depth(0.0f), m_unk234(0x80), m_unk238(0.0f), m_length(0.0f), m_height(0.0f),
          m_angle(0.0f), m_unk248(Vec3::c_zero), m_unk254(Vec2::c_zero), m_unk25C(0)
    {
        m_corners.SetSize(4);
        m_texturePositions.SetSize(4);
        m_colors.SetSize(12);
        m_localBounds.SetEmpty();
        m_lines.resize(2);
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    void UpdateShape(FriseConfig* config, u32 flags);
    void AddPoints(PointList& points, u32 flags, u32 line);
    void MakePatch(const FluidLayerConfig& config, const Vector<FluidPartConfig>& parts, const Vec2Triple& transform, FluidPatch& patch, f32 scale);

    // The heights that are shown
    SmallVector<Vec2, 1, 5>& GetWave(u32 i) { return m_unk25C ? m_unk1C4[i] : m_unk17C[i]; }
    SmallVector<Vec2, 1, 5>& GetMovingWave(u32 i) { return m_unk17C[i]; }

    FixedArray<Vec2, 4> m_corners;
    FixedArray<Vec2, 4> m_texturePositions;
    FixedArray<ColorInteger, 12> m_colors;  // four for each part
    Material m_material;
    Vec2 m_unk16C;
    u32 m_unk174;
    f32 m_depth;
    SmallVector<Vec2, 1, 5> m_unk17C[3];
    SmallVector<Vec2, 1, 5> m_unk1C4[3];
    SmallVector<u8, 1, 5> m_unk20C;
    SmallVector<u8, 1, 5> m_unk220;
    u32 m_unk234;
    f32 m_unk238;
    f32 m_length;
    f32 m_height;
    f32 m_angle;
    Vec3 m_unk248;
    Vec2 m_unk254;
    u32 m_unk25C;
    Vector<FluidLine> m_lines;  // the collision lines of its high and low side
    FluidLine m_outline;        // its index is that of the first edge
    Aabb m_localBounds;
    Aabb m_bounds;
};

// How a layer differs from the side itself
struct FluidLayerConfig {
    FluidLayerConfig()
        : m_unk0(1.0f), m_depth(0.0f), m_unk8(0), m_unkC(0), m_unk10(1.0f), m_unk14(1.0f), m_unk18(1.0f), m_unk1C(0.0f)
    {
    }

    static const char* GetTypeName() { return NULL; }
    void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    void SerializeMembers(Serializer& serializer, u32 flags)
    {
        serializer.SerializeF32(NULL, m_unk0);
        serializer.SerializeF32(NULL, m_depth);
        serializer.SerializeS32(NULL, m_unk8);
        serializer.SerializeS32(NULL, m_unkC);
        serializer.SerializeF32(NULL, m_unk10);
        serializer.SerializeF32(NULL, m_unk14);
        serializer.SerializeF32(NULL, m_unk18);
        serializer.SerializeF32(NULL, m_unk1C);
    }

    f32 m_unk0;
    f32 m_depth;
    s32 m_unk8;
    s32 m_unkC;
    f32 m_unk10;
    f32 m_unk14;
    f32 m_unk18;
    f32 m_unk1C;
};

// A side as it is drawn
struct FluidLayer {
    FluidLayer() : m_side(NULL), m_index(0), m_scale(1.0f) { m_transform.Reset(); }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    FluidSide* m_side;
    u32 m_index;  // of the side
    FluidLayerConfig m_config;
    Vec2Triple m_transform;
    f32 m_scale;
    Vector<FluidPartConfig> m_parts;
};

// A surface that moves when something touches it
class FluidSurface {
public:
    FluidSurface() : m_unk60(0), m_unk64(1.0f), m_object(NULL), m_unkB4(1) { m_frise.Clear(); }
    ~FluidSurface();

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    void SetParts(const Vector<FluidPartConfig>& x) { m_parts = x; }
    void SetFrise(Pickable* object);
    void ResetHeights();
    void AddObject(ObjectReference object);
    void RemoveObject(ObjectReference object);
    void AddMover(ObjectReference object, const Vec2& position, f32 radius, f32 unk1, f32 unk2, u32 unk3, u32 unk4);
    void RemoveMover(ObjectReference object, const Vec2& position, u32 unk);
    void Hit(const Vec2& position, u32 unk1, f32 unk2, f32 unk3, f32 unk4);
    void Update(f32 time);
    void UpdateSimple(f32 time);
    void MakeLayers(u32 after, u32 before, bbool unk);
    void AddLayers(s32 direction, f32 unk1, f32 unk2, f32 unk3, f32 unk4, f32 unk5);
    void UpdateBounds(Aabb& bounds);
    void SpawnObject(const Path& path);
    void AttachObject();
    void Clear();

    Frise* GetFrise() const { return static_cast<Frise*>(m_frise.GetValid()); }
    void ReleaseWaveMakers();
    void SetHeight(u32 part, f32 x)
    {
        if (part < m_parts.size())
            m_parts[part].m_unk50 = x;
    }
    void SpreadWave(Frise* frise, FriseConfig* config, s32 side, s32 start, s32 first, s32 last, s32 step, bbool isRandom, s32 width, f32 force);
    void MakeWave(Vec2& position, f32& strength, bbool isRandom, u32& side, u32& point, f32 force, f32 radius, f32 unk, f32 direction);
    void ApplyWaveMakers(Frise* frise, FriseConfig* config);
    void MakeWaves(FriseConfig* config);
    void UpdateMovers();
    void DampEnds(FriseConfig* config);
    void MoveWaves(Frise* frise, FriseConfig* config);
    void MoveLines(Frise* frise, FriseConfig* config, const Vec2Triple& transform);
    f32 GetLineHeight(FriseConfig* config, FluidSide& side, u32 index, u32 line, s32 point, u32& material);
    u8 GetPart(const FluidSide* side, u32 index, s32 point) const;
    void MoveSimpleLines(Frise* frise, FriseConfig* config, const Vec2Triple& transform);
    void MoveOutline(Frise* frise, FriseConfig* config, const Vec2Triple& transform);
    void MoveTextures(f32 time);
    void SendEvent(u32 side, u32 point, s32 kind);
    void BlendWaves(FriseConfig* config);

    ObjectReference m_frise;
    Vector<FluidSide> m_sides;
    Vector<FluidLayer> m_layers;
    SmallVector<FluidMover, 1, 5> m_movers;
    SmallVector<ObjectReference, 1, 5> m_unk4C;
    s32 m_unk60;
    f32 m_unk64;
    Vector<FluidPartConfig> m_parts;
    SmallVector<FluidWaveMaker*, 1, 5> m_waveMakers[3];  // for each wave
    Pickable* m_object;  // it is as large as the fluid
    s32 m_unkB4;
    Vector<FluidPrimitive> m_primitives;  // one for each texture and depth
};

struct FriseFluid {
    static const char* GetTypeName() { return MakeTypeName<FriseFluid>(); }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    FluidSurface m_surface;
    Aabb m_localBounds;
    Aabb m_bounds;
};

}  // namespace engine

#endif  // ENGINE_FRISE_PARTS_H
