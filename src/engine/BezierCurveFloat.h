#ifndef ENGINE_BEZIER_CURVE_FLOAT_H
#define ENGINE_BEZIER_CURVE_FLOAT_H

#include "ObjectFactory.h"
#include "Serializer.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

// A value at a time
struct KeyFloat {
    KeyFloat() : m_position(0.0f, 0.0f), m_in(0.0f, 0.0f), m_out(0.0f, 0.0f) {}

    static const char* GetTypeName() { return NULL; }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec2 m_position;  // x is the time
    Vec2 m_in;        // the control point before it
    Vec2 m_out;       // the control point after it
};

// A value that depends on the time
class BezierCurveFloatInterface : public FactoryObject {
public:
    static const u32 c_id = 0x78C6DE6A;

    static const char* GetTypeName() { return NULL; }
    static BezierCurveFloatInterface* New() { return new (MemoryId_Serializer) BezierCurveFloatInterface; }

    virtual bbool IsClass(u32 id) const { return id == c_id; }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual f32 GetValue(f32 time) const { return 0.0f; }
    virtual f32 GetValue(f64 time) const { return 0.0f; }
    virtual f32 GetValue(s32 time) const { return 0.0f; }
    virtual bbool IsEmpty() const { return 1; }
    virtual u32 GetKeyCount() const { return 0; }

    void SerializeMembers(Serializer& serializer, u32 flags);
};

class BezierCurveFloatEmpty : public BezierCurveFloatInterface {
public:
    static const u32 c_id = 0x165181F0;

    static BezierCurveFloatEmpty* New() { return new (MemoryId_Serializer) BezierCurveFloatEmpty; }

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return BezierCurveFloatInterface::IsClass(id);
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }

    void SerializeMembers(Serializer& serializer, u32 flags);
};

class BezierCurveFloatConstant : public BezierCurveFloatInterface {
public:
    static const u32 c_id = 0xB7914191;

    static BezierCurveFloatConstant* New() { return new (MemoryId_Serializer) BezierCurveFloatConstant; }

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return BezierCurveFloatInterface::IsClass(id);
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual f32 GetValue(f32 time) const { return m_value; }
    virtual f32 GetValue(f64 time) const { return m_value; }
    virtual f32 GetValue(s32 time) const { return m_value; }
    virtual bbool IsEmpty() const { return 0; }
    virtual u32 GetKeyCount() const { return 1; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 m_value;
};

// Between two keys. In spite of its name it is a curve
class BezierCurveFloatLinear : public BezierCurveFloatInterface {
public:
    static const u32 c_id = 0x4DE6D871;

    static BezierCurveFloatLinear* New() { return new (MemoryId_Serializer) BezierCurveFloatLinear; }

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return BezierCurveFloatInterface::IsClass(id);
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return New(); }
    virtual f32 GetValue(f32 time) const;
    virtual f32 GetValue(f64 time) const { return GetValue(f32(time)); }
    virtual f32 GetValue(s32 time) const { return GetValue(f32(time)); }
    virtual bbool IsEmpty() const { return 0; }
    virtual u32 GetKeyCount() const { return 2; }

    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec2 m_start;
    Vec2 m_out;
    Vec2 m_end;
    Vec2 m_in;
};

// Any number of keys
class BezierCurveFloatMulti : public BezierCurveFloatInterface {
public:
    static const u32 c_id = 0xE2BC4FB2;

    BezierCurveFloatMulti();

    static BezierCurveFloatMulti* New();

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return BezierCurveFloatInterface::IsClass(id);
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const;
    virtual f32 GetValue(f32 time) const;
    virtual f32 GetValue(f64 time) const { return GetValue(f32(time)); }
    virtual f32 GetValue(s32 time) const { return GetValue(f32(time)); }
    virtual bbool IsEmpty() const { return m_keys.size() == 0; }
    virtual u32 GetKeyCount() const { return m_keys.size(); }

    void SerializeMembers(Serializer& serializer, u32 flags);
    Vector<KeyFloat>& GetKeys() { return m_keys; }

private:
    Vector<KeyFloat> m_keys;
};

// Holds whichever of them is the smallest
class BezierCurveFloat {
public:
    BezierCurveFloat();

    static const char* GetTypeName() NEVER_INLINE;

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    f32 GetValue(f64 time) const { return m_curve->GetValue(time); }
    bbool IsEmpty() const { return m_curve->IsEmpty(); }

private:
    static BezierCurveFloatEmpty s_empty;

    void Simplify();
    void MakeMulti();
    void ReplaceEmpty();
    void RestoreEmpty();

    BezierCurveFloatInterface* m_curve;
};

// The name is left out of this version
inline const char* BezierCurveFloat::GetTypeName() { return NULL; }

}  // namespace engine

#endif  // ENGINE_BEZIER_CURVE_FLOAT_H
