#ifndef ENGINE_MASK_RESOLVER_COMPONENT_H
#define ENGINE_MASK_RESOLVER_COMPONENT_H

#include "ActorComponent.h"
#include "MaskResolver.h"

namespace engine {

class MaskResolverComponent_Template;

// Uses the light that was drawn so far as a mask for what is behind the
// component. The names of the members are guesses
class MaskResolverComponent : public ActorComponent {
public:
    static const u32 c_id = 0x93D66A6E;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    MaskResolverComponent();
    virtual ~MaskResolverComponent() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaskResolverComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* views);
    virtual void Load(u32 mode);

private:
    const MaskResolverComponent_Template* GetTemplate() const;
    void UpdateBounds();

    MaskResolver m_resolver;
    bbool m_clearsFrontLight;
    Color m_frontLightColor;
    bbool m_clearsBackLight;
    Color m_backLightColor;
    bbool m_isFrontLightInverted;
    bbool m_isBackLightInverted;
    u32 m_blurSize;
    u32 m_blurQuality;
};

class MaskResolverComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0x8B4B2DF2;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    MaskResolverComponent_Template();
    virtual ~MaskResolverComponent_Template() {}

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) MaskResolverComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) MaskResolverComponent; }
    virtual u32 GetComponentId() const { return MaskResolverComponent::c_id; }

    bbool HasFrontLight() const { return m_hasFrontLight; }
    bbool HasBackLight() const { return m_hasBackLight; }

private:
    bbool m_hasFrontLight;
    bbool m_hasBackLight;
};

inline const MaskResolverComponent_Template* MaskResolverComponent::GetTemplate() const
{
    return static_cast<const MaskResolverComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_MASK_RESOLVER_COMPONENT_H
