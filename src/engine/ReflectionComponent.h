#ifndef ENGINE_REFLECTION_COMPONENT_H
#define ENGINE_REFLECTION_COMPONENT_H

#include "ActorComponent.h"

namespace engine {

// Tells the views where the surface is that everything is reflected on
class ReflectionComponent : public ActorComponent {
public:
    static const u32 c_id = 0xD65D8737;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    ReflectionComponent();
    virtual ~ReflectionComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ReflectionComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);

private:
    void UpdateBounds();
};

class ReflectionComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x3B421FA6;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    ReflectionComponent_Template();
    virtual ~ReflectionComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ReflectionComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) ReflectionComponent; }
    virtual u32 GetComponentId() const { return ReflectionComponent::c_id; }
};

}  // namespace engine

#endif  // ENGINE_REFLECTION_COMPONENT_H
