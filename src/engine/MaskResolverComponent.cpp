#include "MaskResolverComponent.h"

#include "Aabb.h"
#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Scene.h"
#include "Serializer.h"

namespace engine {

void MaskResolverComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaskResolverComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_clearsFrontLight);
    serializer.SerializeColor(NULL, m_frontLightColor);
    serializer.SerializeS32(NULL, m_clearsBackLight);
    serializer.SerializeColor(NULL, m_backLightColor);
    serializer.SerializeS32(NULL, m_isFrontLightInverted);
    serializer.SerializeS32(NULL, m_isBackLightInverted);
    serializer.SerializeU32(NULL, m_blurSize);
    serializer.SerializeU32(NULL, m_blurQuality);
}

MaskResolverComponent::MaskResolverComponent()
    : m_clearsFrontLight(1), m_frontLightColor(1.0f, 0.5f, 0.5f, 0.5f), m_clearsBackLight(1), m_backLightColor(1.0f, 0.0f, 0.0f, 0.0f),
      m_isFrontLightInverted(0), m_isBackLightInverted(0), m_blurSize(1), m_blurQuality(8)
{
}

void MaskResolverComponent::Update(f32 time) { UpdateBounds(); }

void MaskResolverComponent::UpdateBounds()
{
    Aabb bounds(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
    bounds.Scale(m_actor->GetScale());
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    m_actor->AddToBounds(bounds);
}

void MaskResolverComponent::Draw(void* views)
{
    bbool clearsFront = m_clearsFrontLight;
    Color front(m_frontLightColor);
    bbool clearsBack = m_clearsBackLight;
    Color back(m_backLightColor);
    m_resolver.SetClearFrontLight(clearsFront, front);
    m_resolver.SetClearBackLight(clearsBack, back);
    m_resolver.SetFrontLightInverted(m_isFrontLightInverted);
    m_resolver.SetBackLightInverted(m_isBackLightInverted);
    m_resolver.SetBlurSize(m_blurSize);
    m_resolver.SetBlurQuality(m_blurQuality);
    RenderWorld* world = m_actor->GetScene()->GetRenderWorld();
    GetGfx()->m_worlds.AddMesh(views, &m_resolver, m_actor->GetDepth(), m_actor->GetHandle(), world);
}

void MaskResolverComponent::Load(u32 mode)
{
    m_resolver.SetHasFrontLight(GetTemplate()->HasFrontLight());
    m_resolver.SetHasBackLight(GetTemplate()->HasBackLight());
    UpdateBounds();
}

void MaskResolverComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaskResolverComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_hasFrontLight);
    // The name that older files have for it
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        serializer.SerializeS32(NULL, m_hasFrontLight);
    serializer.EndCondition();
    serializer.SerializeS32(NULL, m_hasBackLight);
}

MaskResolverComponent_Template::MaskResolverComponent_Template() : m_hasFrontLight(1), m_hasBackLight(1) {}

}  // namespace engine
