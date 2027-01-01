#ifndef ENGINE_POLY_LINE_H
#define ENGINE_POLY_LINE_H

#include "Aabb.h"
#include "BaseObject.h"
#include "Serializer.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class PhysCollider;
class PhysShapePolyline;
class Pickable;
class PolyLine;

// Points with an edge from each to the next one
class PointList {
public:
    struct Point {
        enum Type {
            Type_Unk0,
            Type_Unk1,
            Type_Unk2,
            Type_Unk3
        };

        Point()
        {
            m_position = Vec2::c_zero;
            m_edge = Vec2::c_zero;
            m_direction = Vec2::c_zero;
            m_length = 0.0f;
            m_type = Type_Unk0;
            m_scale = 1.0f;
            m_unk18 = 0;
        }
        Point(const Vec2& position) : m_edge(Vec2::c_zero), m_direction(Vec2::c_zero), m_position(position)
        {
            m_length = 0.0f;
            m_type = Type_Unk0;
            m_scale = 1.0f;
            m_unk18 = 0;
        }

        static const char* GetTypeName();
        void Serialize(Serializer& serializer, u32 flags);
        void SerializeMembers(Serializer& serializer, u32 flags);

        ~Point() {}

        void SetScale(f32 x) { m_scale = Max(x, 0.0f); }

        Vec2 m_edge;       // to the next point
        Vec2 m_direction;  // the same with a length of 1
        f32 m_length;
        u32 m_type;
        s32 m_unk18;
        Vec2 m_position;
        StringId m_material;
        f32 m_scale;
    };

    PointList() : m_loopChanged(0), m_length(0.0f) { m_isLoop = 0; }
    ~PointList();

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    u32 GetSize() const { return m_points.size(); }
    const Vec2& GetPosition(u32 i) const { return m_points[i].m_position; }
    const StringId& GetMaterial(u32 i) const { return m_points[i].m_material; }
    u32 GetEdgeCount() const { return m_points.size() == 0 ? 0 : m_points.size() - 1; }

    Vector<Point>& GetPoints() { return m_points; }
    const Vector<Point>& GetPoints() const { return m_points; }
    bbool& GetLoop() { return m_isLoop; }
    bbool IsLoop() const { return m_isLoop; }

    // Puts a point before the one with the index, or at the end if there is none
    void Add(const Vec2& position, s32 index);
    void SetPosition(const Vec2& position, u32 index);
    void SetMaterial(const StringId& material);
    void SetMaterial(const StringId& material, u32 index);
    void ResetScale();
    void Clear()
    {
        m_points.clear();
        SetLoop(0);
    }
    // Whether the last point is connected to the first one. The points are
    // changed by the next update
    void ChangeLoop(bbool isLoop);
    // The same, for points that are right already
    void SetLoop(bbool isLoop);
    void UpdateLoop();
    void UpdateEdge(u32 i);
    void UpdateEdges();

private:
    Vector<Point> m_points;
    bbool m_isLoop;
    bbool m_loopChanged;
    f32 m_length;
};

// The lines before and after a line, which share a point with it
struct PolyLineConnection {
    PolyLineConnection() : m_previous(NULL), m_next(NULL), m_owner(NULL), m_position(Vec2::c_zero), m_index(-1) {}

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.Unk14(NULL, 0);
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            serializer.SerializeU32(NULL, m_index);
            serializer.SerializeVec2(NULL, m_position);
            serializer.EndObject();
        }
        serializer.Unk18(NULL, 0);
    }

    void Clear();
    void Disconnect(PolyLine* line);
    void Connect(PolyLine* previous);
    // Moves the first point to the position
    void Connect(PolyLine* previous, const Vec2& position);

    PolyLine* m_previous;
    PolyLine* m_next;
    PolyLine* m_owner;
    Vec2 m_position;  // of the first point before it was connected
    u32 m_index;
};

// A line of connected points, which objects can touch
class PolyLine : public BaseObject {
public:
    static const u32 c_id = 0x732A7AA3;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == BaseObject::c_id;
    }

    static const char* GetTypeName();

    PolyLine();
    virtual ~PolyLine();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return NewObject<PolyLine>(); }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);

    // Nobody can find it by its handle afterwards
    void RemoveHandle();
    void Update();
    void Clear();
    // Only copies the points and what comes from them
    void CopyPoints(const PolyLine& x);

    const Aabb& GetBounds() const { return m_bounds; }
    void SetOwner(Pickable* x) { m_owner = x; }
    void SetDepth(f32 x) { m_depth = x; }
    PhysCollider* GetCollider() const { return m_collider; }
    void SetCollider(PhysCollider* x) { m_collider = x; }
    PhysShapePolyline* GetShape() const { return m_shape; }
    void SetShape(PhysShapePolyline* x) { m_shape = x; }
    PolyLineConnection& GetConnection() { return m_connection; }
    const PointList& GetPoints() const { return m_points; }
    void SetPoints(const PointList& x) { m_points = x; }
    Pickable* GetOwner() const { return m_owner; }
    void Add(const Vec2& position, s32 index = -1)
    {
        m_points.Add(position, index);
        SetChanged();
    }
    void ChangeLoop(bbool isLoop) { m_points.ChangeLoop(isLoop); }
    void SetMaterial(const StringId& material) { m_points.SetMaterial(material); }
    void SetMaterial(const StringId& material, u32 index)
    {
        m_points.SetMaterial(material, index);
    }
    // With its collider and shape
    void Destroy();
    void SetPosition(const Vec2& position, u32 index)
    {
        m_points.SetPosition(position, index);
        SetChanged();
    }
    void SetChanged() { m_changed = 1; }

private:
    friend struct PolyLineConnection;

    Pickable* m_owner;
    PhysCollider* m_collider;
    PhysShapePolyline* m_shape;
    f32 m_unk14;
    PolyLineConnection m_connection;
    Pickable* m_object;  // it belongs to it
    PointList m_points;
    Aabb m_bounds;
    f32 m_depth;
    u32 m_changed : 1;
    u32 m_isHandleRemoved : 1;
};

}  // namespace engine

#endif  // ENGINE_POLY_LINE_H
