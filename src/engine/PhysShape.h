#ifndef ENGINE_PHYS_SHAPE_H
#define ENGINE_PHYS_SHAPE_H

#include "Aabb.h"
#include "ObjectFactory.h"
#include "PolyLine.h"
#include "Serializer.h"

namespace engine {

// What an object looks like for collisions
class PhysShape : public FactoryObject {
public:
    static const u32 c_id = 0x9A8F1B0D;

    static bbool IsClassId(u32 id) { return id == c_id; }

    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags) = 0;
    virtual void* Create() const { return NULL; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags) = 0;
    // The rectangle around the shape at both positions
    virtual void GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const = 0;
    virtual bbool IsValid() const = 0;
};

class PhysShapeCircle : public PhysShape {
public:
    static const u32 c_id = 0xE9CCE480;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return PhysShape::IsClassId(id);
    }

    PhysShapeCircle() : m_radius(0.0f) {}
    explicit PhysShapeCircle(f32 radius) : m_radius(radius) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return new (MemoryId_Serializer) PhysShapeCircle; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const;
    virtual bbool IsValid() const { return m_radius > 0.0f; }

private:
    f32 m_radius;
};

// The shape of a line that belongs to someone else
class PhysShapePolyline : public PhysShape {
public:
    static const u32 c_id = 0xF5A6E50F;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return PhysShape::IsClassId(id);
    }

    PhysShapePolyline() : m_line(NULL) {}
    explicit PhysShapePolyline(PolyLine* line) : m_line(line) {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags)
    {
        serializer.BeginClass(sizeof(*this), 4);
        if (serializer.BeginItem(NULL, 0))
        {
            SerializeMembers(serializer, flags);
            serializer.EndObject();
        }
    }
    virtual void* Create() const { return new (MemoryId_Serializer) PhysShapePolyline; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const;
    virtual bbool IsValid() const { return m_line != NULL; }
    virtual void SetLine(PolyLine* line) { m_line = line; }

protected:
    PolyLine* m_line;
};

// The same for a line that moves. It also knows where the line was before
class PhysShapeMovingPolyline : public PhysShapePolyline {
public:
    static const u32 c_id = 0x1277923C;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return PhysShapePolyline::IsClassId(id);
    }

    PhysShapeMovingPolyline() : m_moved(0) {}
    explicit PhysShapeMovingPolyline(PolyLine* line);

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) PhysShapeMovingPolyline; }
    virtual ~PhysShapeMovingPolyline() {}
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const;
    virtual void SetLine(PolyLine* line);

    // Keeps the points before they move again
    void Update();
    void SetMoved() { m_moved = 1; }

private:
    PolyLine m_previous;
    bbool m_moved;
};

// Something with a shape that can touch others
class PhysCollider {
public:
    void SetChanged() { m_changed = 1; }
    void UpdateBounds();

private:
    u8 m_unk0[0xC];
    Vec2 m_previousPosition;
    Vec2 m_position;
    f32 m_angle;
    u8 m_unk20[0x18];
    PhysShape* m_shape;
    Aabb m_bounds;
    u8 m_unk4C[0x14];
    u32 m_unk60_0 : 1;
    u32 m_changed : 1;
};

inline void PolyLine::Destroy()
{
    m_collider = NULL;
    delete m_shape;
    m_shape = NULL;
    delete this;
}

}  // namespace engine

#endif  // ENGINE_PHYS_SHAPE_H
