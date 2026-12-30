#ifndef ENGINE_CLEAR_COLOR_COMPONENT_H
#define ENGINE_CLEAR_COLOR_COMPONENT_H

#include "ActorComponent.h"

namespace engine {

// Gives the color behind everything and the colors of the lights, if no
// component in front of it does. The names of the light colors are guesses
class ClearColorComponent : public ActorComponent {
public:
    static const u32 c_id = 0xAEBB218B;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    ClearColorComponent();
    virtual ~ClearColorComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ClearColorComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);

    const Color& GetClearColor() const { return m_clearColor; }
    void SetClearColor(const Color& x) { m_clearColor = x; }

private:
    void UpdateBounds();

    Color m_clearColor;
    Color m_frontLightColor;
    Color m_backLightColor;
};

class ClearColorComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0xAA5B5DAD;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    ClearColorComponent_Template();
    virtual ~ClearColorComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) ClearColorComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) ClearColorComponent; }
    virtual u32 GetComponentId() const { return ClearColorComponent::c_id; }
};

}  // namespace engine

#endif  // ENGINE_CLEAR_COLOR_COMPONENT_H
