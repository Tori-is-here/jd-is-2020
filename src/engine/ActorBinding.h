#ifndef ENGINE_ACTOR_BINDING_H
#define ENGINE_ACTOR_BINDING_H

#include "ObjectPath.h"
#include "ObjectReference.h"
#include "Vec.h"

namespace engine {

class Actor;
class Color;

// How an actor follows another one: which one that is, and the place next to it
class ActorBinding {
public:
    // What happens to the scale if that of the parent changes
    enum ScaleMode {
        ScaleMode_Unk0,
        ScaleMode_Unk1,
        ScaleMode_Unk2
    };

    // What it is that is followed
    enum Type {
        Type_Actor,
        Type_Bone,
        Type_Point
    };

    ActorBinding();

    static const char* GetTypeName();

    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    void OnActivate(Actor* actor);
    void OnDeactivate(Actor* actor);

    ObjectPath& GetPath() { return m_path; }
    const ObjectPath& GetPath() const { return m_path; }

    f32 GetParentAlpha() const;
    const Color& GetParentColor() const;

    s32 GetType() const { return m_type; }
    u32 GetTypeValue() const { return m_typeValue; }
    bbool UsesParentFlip() const { return m_useParentFlip; }
    bbool UsesParentAlpha() const { return m_useParentAlpha; }
    bbool UsesParentColor() const { return m_useParentColor; }
    bbool IsRemovedWithParent() const { return m_removeWithParent; }
    u32 GetScaleMode() const { return m_scaleMode; }
    u32 GetUnk64() const { return m_unk64; }
    bbool HasChanged() const { return m_changed; }
    void ClearChanged() { m_changed = 0; }
    void SetParent(const ObjectReference& x) { m_parent = x; }

    bbool IsRuntime() const { return m_isRuntime; }
    void SetRuntime(bbool x) { m_isRuntime = x; }
    void SetType(u32 type, u32 value)
    {
        m_type = type;
        m_typeValue = value;
    }
    void SetUseParentFlip(bbool x) { m_useParentFlip = x; }
    void SetScaleMode(u32 x) { m_scaleMode = x; }
    void SetRemoveWithParent(bbool x) { m_removeWithParent = x; }
    bbool HasOwnScale() const { return m_scaleMode == ScaleMode_Unk2; }

    const ObjectReference& GetParent() const { return m_parent; }

    const Vec3& GetInitialPosition() const { return m_initialPosition; }
    void SetInitialPosition(const Vec3& x)
    {
        m_initialPosition = x;
        m_changed = 1;
    }
    const Vec3& GetPosition() const { return m_position; }
    void SetPosition(const Vec3& x)
    {
        m_position = x;
        m_changed = 1;
    }
    void SetPosition(const Vec2& x)
    {
        m_position.m_x = x.m_x;
        m_position.m_y = x.m_y;
        m_changed = 1;
    }
    const Vec2& GetInitialScale() const { return m_initialScale; }
    void SetInitialScale(const Vec2& x)
    {
        m_initialScale = x;
        m_changed = 1;
    }
    const Vec2& GetScale() const { return m_scale; }
    void SetScale(const Vec2& x)
    {
        m_scale = x;
        m_changed = 1;
    }
    f32 GetAngle() const { return m_angle; }
    f32 GetInitialAngle() const { return m_initialAngle; }
    void SetInitialAngle(f32 x)
    {
        m_initialAngle = x;
        m_changed = 1;
    }
    void SetAngle(f32 x)
    {
        m_angle = x;
        m_changed = 1;
    }

private:
    ObjectPath m_path;
    u32 m_scaleMode : 2;
    u32 m_useParentFlip : 1;
    u32 m_useParentAlpha : 1;
    u32 m_useParentColor : 1;
    u32 m_removeWithParent : 1;
    s32 m_type;  // a Type
    u32 m_typeValue;
    bbool m_isRuntime;  // the game made it, it isn't from the scene's file
    ObjectReference m_parent;
    Vec3 m_initialPosition;
    Vec3 m_position;
    Vec2 m_initialScale;
    Vec2 m_scale;
    f32 m_initialAngle;
    f32 m_angle;
    u32 m_unk64;
    bbool m_changed;
};

// The actors that follow another one
class ActorChildren {
public:
    ActorChildren();

    void SetOwner(Actor* actor);
    void Add(Actor* child, bbool unk);
    void Remove(Actor* child);
    Actor* Find(const char* name);
    void Activate();
    void Deactivate();
    void Update(f32 time);
    // Puts the child to its place, and also those that follow it if recursive
    void UpdateChild(Actor* child, ActorBinding* binding, bbool recursive);
    void Unk1520F4();
    void UnbindAll();
    void OnParentRemoved();
    // What the place is relative to
    bbool GetBasePlace(const ActorBinding* binding, Vec3& position, f32& angle) const;
    // These turn a place that is relative to the owner into one of the scene, or back
    bbool GetScenePlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition, f32& toAngle);
    bbool GetInitialScenePlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition, f32& toAngle);
    bbool GetLocalPlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition, f32& toAngle);
    bbool GetInitialLocalPlace(const ActorBinding* binding, const Vec3& position, f32 angle, Vec3& toPosition, f32& toAngle);
    void PlaceChild(Actor* child);
    bbool HasOwnerMoved();

    u32 GetCount() const { return m_children.size(); }
    Actor* Get(u32 i)
    {
        void* object = m_children[i].Get();
        return static_cast<Actor*>(object);
    }
    const Vector<ObjectReference>& GetAll() const { return m_children; }
    Vector<ObjectReference>& GetAll() { return m_children; }

private:
    u32 FindIndex(Handle handle) const;
    void RemoveAt(u32 i);

    Actor* m_owner;
    Vector<ObjectReference> m_children;
};

}  // namespace engine

#endif  // ENGINE_ACTOR_BINDING_H