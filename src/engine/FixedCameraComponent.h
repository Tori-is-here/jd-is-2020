#ifndef ENGINE_FIXED_CAMERA_COMPONENT_H
#define ENGINE_FIXED_CAMERA_COMPONENT_H

#include "BaseCameraComponent.h"

namespace engine {

// Keeps the camera at a place next to the actor
class FixedCameraComponent : public BaseCameraComponent {
public:
    static const u32 c_id = 0x461D3103;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return BaseCameraComponent::IsClassId(id);
    }

    FixedCameraComponent() : m_offset(0.0f, 0.0f, 10.0f) {}
    virtual ~FixedCameraComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) FixedCameraComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);
    virtual void GetView(CameraView& view);
    virtual void Send(GameEvent* event);

private:
    Vec3 m_offset;
};

class FixedCameraComponent_Template : public BaseCameraComponent_Template {
public:
    static const u32 c_id = 0xC4B49CE8;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return BaseCameraComponent_Template::IsClassId(id);
    }

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) FixedCameraComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) FixedCameraComponent; }
    virtual u32 GetComponentId() const { return FixedCameraComponent::c_id; }
    virtual ~FixedCameraComponent_Template() {}
};

}  // namespace engine

#endif  // ENGINE_FIXED_CAMERA_COMPONENT_H
