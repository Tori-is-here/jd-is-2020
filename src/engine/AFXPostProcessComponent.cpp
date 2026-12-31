#include "AFXPostProcessComponent.h"

#include "Actor.h"
#include "GfxAdapter.h"
#include "Scene.h"
#include "Serializer.h"

namespace engine {

void AFXPostProcessComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AFXPostProcessComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_blur, flags);
    SerializeMember(serializer, m_glow, flags);
    SerializeMember(serializer, m_colorChange, flags);
    SerializeMember(serializer, m_effect60, flags);
    SerializeMember(serializer, m_effect68, flags);
    SerializeMember(serializer, m_effect74, flags);
    SerializeMember(serializer, m_effect80, flags);
    SerializeMember(serializer, m_effect88, flags);
    SerializeMember(serializer, m_effectAC, flags);
    SerializeMember(serializer, m_effectBC, flags);
    SerializeMember(serializer, m_effectCC, flags);
    SerializeMember(serializer, m_effectEC, flags);
}

AFXPostProcessComponent::AFXPostProcessComponent()
{
    m_factor.SetType(ActorInput::Type_Float);
    m_factor.m_float = 0.0f;
    m_alpha.SetType(ActorInput::Type_Float);
    m_alpha.m_float = 1.0f;
    m_parameters = new (MemoryId_AfterFx) PostProcessParameters;
    m_unk14 = 0;
    m_isVisible = 0;
}

AFXPostProcessComponent::~AFXPostProcessComponent()
{
    delete m_parameters;
    m_parameters = NULL;
}

void AFXPostProcessComponent::Update(f32 time)
{
    f32 factor = m_factor.GetFloat();
    m_isVisible = (m_blur.m_enabled || m_glow.m_enabled || m_colorChange.m_enabled || m_effect60.m_enabled || m_effect68.m_enabled || m_effect74.m_enabled || m_effect80.m_enabled || m_effect88.m_enabled || m_effectAC.m_enabled || m_effectBC.m_enabled || m_effectCC.m_enabled || m_effectEC.m_enabled) && factor > 0.0f;
    if (m_isVisible)
    {
        f32 factor = 0.0f, alpha = factor;
        if (m_factor.m_type == ActorInput::Type_Float)
            factor = m_factor.m_float;
        if (m_alpha.m_type == ActorInput::Type_Float)
            alpha = m_alpha.m_float;
        m_parameters->SetFactor(factor *= alpha);
        m_parameters->SetBlur(m_blur);
        m_parameters->SetGlow(m_glow);
        m_parameters->SetColorChange(m_colorChange);
        m_parameters->SetEffect60(m_effect60);
        m_parameters->SetEffect68(m_effect68);
        m_parameters->SetEffect74(m_effect74);
        m_parameters->SetEffect80(m_effect80);
        m_parameters->SetEffect88(m_effect88);
        m_parameters->SetEffectAC(m_effectAC);
        m_parameters->SetEffectBC(m_effectBC);
        m_parameters->SetEffectCC(m_effectCC);
        m_parameters->SetEffectEC(m_effectEC);
        UpdateBounds();
    }
}

void AFXPostProcessComponent::Draw(void* unk)
{
    if (m_isVisible)
        GetGfx()->m_worlds.AddPostProcess(unk, m_parameters, m_actor->GetDepth(), ObjectReference::c_none, m_actor->GetScene()->GetRenderWorld());
}

void AFXPostProcessComponent::Load(u32 mode)
{
    UpdateBounds();
    const ActorInput::Description& factor = GetTemplate()->GetFactor();
    if (factor.m_name.IsValid())
        m_factor.Init(factor);
    const ActorInput::Description& alpha = GetTemplate()->GetAlpha();
    if (alpha.m_name.IsValid())
    {
        m_alpha.m_name = alpha.m_name;
        // The game resets the wrong one here
        if (factor.m_type == ActorInput::Type_Float)
            m_factor.m_float = 0.0f;
        else
            m_factor.m_uint = 0;
    }
    if (m_effectCC.m_enabled)
        m_effectCC.m_texture = GetTemplate()->GetTexture();
    m_actor->AddListener(EventSetFloatInput::c_id, this);
}

void AFXPostProcessComponent::ReceiveEvent(GameEvent* event)
{
    if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
    {
        f32 value = input->GetValue();
        StringId id = input->GetName();
        if (m_factor.m_name.Get() == id.Get())
            m_factor.m_float = value;
        if (m_alpha.m_name.Get() == id.Get())
            m_alpha.m_float = value;
    }
}

void AFXPostProcessComponent::UpdateBounds()
{
    Aabb bounds(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
    bounds.Scale(m_actor->GetScale());
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    m_actor->AddToBounds(bounds);
}

void AFXPostProcessComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AFXPostProcessComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_factor, flags);
    SerializeMember(serializer, m_alpha, flags);
    serializer.SerializePath(NULL, m_texturePath);
}

AFXPostProcessComponent_Template::AFXPostProcessComponent_Template() {}

bbool AFXPostProcessComponent_Template::Load(bbool unk)
{
    if (!m_texturePath.IsDefault())
        m_texture = m_actorTemplate->LoadTexture(0, m_texturePath);
    return 1;
}

void AFXPostProcessComponent_Template::Unload(bbool unk)
{
    if (m_texture.IsValid())
        m_actorTemplate->UnloadTexture(m_texture);
}

}  // namespace engine
