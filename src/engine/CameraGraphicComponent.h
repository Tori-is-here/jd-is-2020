#ifndef ENGINE_CAMERA_GRAPHIC_COMPONENT_H
#define ENGINE_CAMERA_GRAPHIC_COMPONENT_H

#include "CameraFeed.h"
#include "MaterialGraphicComponent.h"

namespace engine {

// Shows what the player's camera sees
class CameraGraphicComponent : public MaterialGraphicComponent, public CameraFeedUser {
public:
    static const u32 c_id = 0xC7604FA1;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicComponent::IsClassId(id);
    }

    CameraGraphicComponent() {}
    virtual ~CameraGraphicComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) CameraGraphicComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Update(f32 time);
    virtual void Unk64();
    virtual void Unk68();
    virtual void Unk88();
    virtual const char* GetName() { return "CameraGraphicComponent"; }
};

class CameraGraphicComponent_Template : public MaterialGraphicComponent_Template {
public:
    static const u32 c_id = 0x09C26AAB;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return MaterialGraphicComponent_Template::IsClassId(id);
    }

    CameraGraphicComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) CameraGraphicComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) CameraGraphicComponent; }
    virtual u32 GetComponentId() const { return CameraGraphicComponent::c_id; }
};

}  // namespace engine

#endif  // ENGINE_CAMERA_GRAPHIC_COMPONENT_H
