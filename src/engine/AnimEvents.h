#ifndef ENGINE_ANIM_EVENTS_H
#define ENGINE_ANIM_EVENTS_H

#include "GameEvent.h"
#include "StringId.h"
#include "Vec.h"

namespace engine {

class Archive;

// The names of these classes are confirmed by their ids

// Says that the animation got to a marker
class AnimMarkerEvent : public GameEvent {
public:
    static const u32 c_id = 0x2CF531DD;

    enum Type {
        Type_Marker,
        Type_FX,
        Type_Animation,
        Type_Gameplay,
        Type_Polyline,
        Type_Partition
    };

    AnimMarkerEvent() : m_bone(-1), m_localPosition(Vec2::c_zero), m_position(Vec2::c_zero) {}

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimMarkerEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual u32 GetType() const { return Type_Marker; }
    virtual void SerializeData(Archive& archive);

    u32 m_bone;  // or -1 for the first one
    StringId m_name;
    Vec2 m_localPosition;
    Vec2 m_position;
    StringId m_unk28;
};

// Starts or stops an effect
class AnimFXEvent : public AnimMarkerEvent {
public:
    static const u32 c_id = 0xDFBC62A3;

    AnimFXEvent() : m_start(1) {}

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        if (id == AnimMarkerEvent::c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimFXEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual u32 GetType() const { return Type_FX; }
    virtual void SerializeData(Archive& archive);

    bbool m_start;
};

// Says that another animation can start
class AnimAnimationEvent : public AnimMarkerEvent {
public:
    static const u32 c_id = 0x4688603B;

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        if (id == AnimMarkerEvent::c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimAnimationEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual u32 GetType() const { return Type_Animation; }
};

// For the rules of the game
class AnimGameplayEvent : public AnimMarkerEvent {
public:
    static const u32 c_id = 0xA2242335;

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        if (id == AnimMarkerEvent::c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimGameplayEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual u32 GetType() const { return Type_Gameplay; }
};

// Says that a polyline of the animation got to a marker
class AnimPolylineEvent : public AnimMarkerEvent {
public:
    static const u32 c_id = 0xF366A28D;

    AnimPolylineEvent() : m_points(NULL), m_count(0) {}

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        if (id == AnimMarkerEvent::c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimPolylineEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual u32 GetType() const { return Type_Polyline; }
    virtual void SerializeData(Archive& archive);

    StringId GetPolyline() const { return m_polyline; }
    void SetPoints(const Vec2* points, u32 count);

private:
    StringId m_polyline;
    const Vec2* m_points;
    u32 m_count;
};

// Divides the animation
class AnimPartitionEvent : public AnimMarkerEvent {
public:
    static const u32 c_id = 0xC301A504;

    AnimPartitionEvent() : m_unk2C(0.0f) {}

    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        if (id == AnimMarkerEvent::c_id)
            return 1;
        return id == GameEvent::c_id;
    }
    virtual u32 GetClassId() const { return c_id; }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AnimPartitionEvent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual u32 GetType() const { return Type_Partition; }
    virtual void SerializeData(Archive& archive);

private:
    f32 m_unk2C;
};

}  // namespace engine

#endif  // ENGINE_ANIM_EVENTS_H
