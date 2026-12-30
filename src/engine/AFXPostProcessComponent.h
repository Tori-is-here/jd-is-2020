#ifndef ENGINE_AFX_POST_PROCESS_COMPONENT_H
#define ENGINE_AFX_POST_PROCESS_COMPONENT_H

#include "ActorComponent.h"
#include "ActorInput.h"
#include "PostEffects.h"

namespace engine {

class AFXPostProcessComponent_Template;

// Changes the picture of everything that is drawn before it
class AFXPostProcessComponent : public ActorComponent {
public:
    static const u32 c_id = 0x2B349E69;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return id == ActorComponent::c_id;
    }

    AFXPostProcessComponent();
    virtual ~AFXPostProcessComponent();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AFXPostProcessComponent; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool NeedsUpdate() const { return 1; }
    virtual bbool NeedsDraw() const { return 1; }
    virtual void Update(f32 time);
    virtual void Draw(void* unk);
    virtual void Load(u32 mode);
    virtual void ReceiveEvent(GameEvent* event);

private:
    const AFXPostProcessComponent_Template* GetTemplate() const;
    void UpdateBounds();

    PostProcessParameters* m_parameters;
    u32 m_unk14;
    bbool m_isVisible;
    ActorInput m_factor;
    ActorInput m_alpha;
    PostEffects::Blur m_blur;
    PostEffects::Glow m_glow;
    PostEffects::Effect60 m_effect60;
    PostEffects::ColorChange m_colorChange;
    PostEffects::Effect68 m_effect68;
    PostEffects::Effect74 m_effect74;
    PostEffects::Effect80 m_effect80;
    PostEffects::Effect88 m_effect88;
    PostEffects::EffectAC m_effectAC;
    PostEffects::EffectBC m_effectBC;
    PostEffects::EffectCC m_effectCC;
    PostEffects::EffectEC m_effectEC;
};

class AFXPostProcessComponent_Template : public ActorComponentTemplate {
public:
    static const u32 c_id = 0xDBC40194;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return ActorComponentTemplate::IsClassId(id);
    }

    AFXPostProcessComponent_Template();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const { return IsClassId(id); }
    virtual void Serialize(Serializer& serializer, u32 flags);
    virtual void* Create() const { return new (MemoryId_Serializer) AFXPostProcessComponent_Template; }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual ActorComponent* CreateComponent() const { return new (MemoryId_Template) AFXPostProcessComponent; }
    virtual u32 GetComponentId() const { return AFXPostProcessComponent::c_id; }
    virtual bbool Load(bbool unk);
    virtual void Unload(bbool unk);
    virtual ~AFXPostProcessComponent_Template() {}

    const ActorInput::Description& GetFactor() const { return m_factor; }
    const ActorInput::Description& GetAlpha() const { return m_alpha; }
    const TextureReference& GetTexture() const { return m_texture; }

private:
    ActorInput::Description m_factor;
    ActorInput::Description m_alpha;
    Path m_texturePath;
    TextureReference m_texture;
};

inline const AFXPostProcessComponent_Template* AFXPostProcessComponent::GetTemplate() const
{
    return static_cast<const AFXPostProcessComponent_Template*>(m_template);
}

}  // namespace engine

#endif  // ENGINE_AFX_POST_PROCESS_COMPONENT_H
