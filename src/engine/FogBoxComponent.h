#ifndef ENGINE_FOG_BOX_COMPONENT_H
#define ENGINE_FOG_BOX_COMPONENT_H

#include "ActorComponent.h"
#include "FogBox.h"

namespace engine {

// Fills the actor's bounds with fog
class FogBoxComponent : public ActorComponent {
public:
    static const u32 c_id = 0xA466E579;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    FogBoxComponent();
    virtual ~FogBoxComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) FogBoxComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);

private:
    Vec2 m_border;
    Color m_nearColor;
    Color m_farColor;
    f32 m_near;
    f32 m_far;
    bbool m_unk40;
    f32 m_unk44;
};

class FogBoxComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x3684DBA9;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    FogBoxComponent_Template();
    virtual ~FogBoxComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) FogBoxComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) FogBoxComponent; }
    virtual u32 GetComponentId() const { return FogBoxComponent::c_id; }
};

}  // namespace engine

#endif  // ENGINE_FOG_BOX_COMPONENT_H
