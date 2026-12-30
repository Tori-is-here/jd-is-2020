#include "ClearColorComponent.h"

#include "Aabb.h"
#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Serializer.h"

namespace engine {

void ClearColorComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ClearColorComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

ClearColorComponent_Template::ClearColorComponent_Template() {}

void ClearColorComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ClearColorComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeColor(NULL, m_clearColor);
    serializer.SerializeColor(NULL, m_frontLightColor);
    serializer.SerializeColor(NULL, m_backLightColor);
}

ClearColorComponent::ClearColorComponent()
    : m_clearColor(1.0f, 0.1f, 0.2f, 0.4f), m_frontLightColor(1.0f, 0.5f, 0.5f, 0.5f), m_backLightColor(1.0f, 0.0f, 0.0f, 0.0f)
{
}

void ClearColorComponent::Load(u32 mode) { UpdateBounds(); }

void ClearColorComponent::Update(f32 time) { UpdateBounds(); }

void ClearColorComponent::Draw(void* views)
{
    f32 depth = m_actor->GetDepth();
    Singleton<GfxAdapter>::s_instance->SetClearColor(m_clearColor, depth);
    Singleton<GfxAdapter>::s_instance->SetFrontLightColor(m_frontLightColor, depth);
    Singleton<GfxAdapter>::s_instance->SetBackLightColor(m_backLightColor, depth);
}

void ClearColorComponent::UpdateBounds()
{
    const Vec2& scale = m_actor->GetScale();
    Aabb bounds(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
    bounds.Scale(scale);
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    m_actor->AddToBounds(bounds);
}

}  // namespace engine
