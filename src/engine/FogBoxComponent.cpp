#include "FogBoxComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GfxAdapter.h"
#include "Serializer.h"

namespace engine {

void FogBoxComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FogBoxComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializeVec2(NULL, m_border);
        serializer.SerializeF32(NULL, m_near);
        serializer.SerializeF32(NULL, m_far);
        serializer.SerializeColor(NULL, m_nearColor);
        serializer.SerializeColor(NULL, m_farColor);
        serializer.SerializeS32(NULL, m_unk40);
        serializer.SerializeF32(NULL, m_unk44);
    }
    serializer.EndCondition();
}

FogBoxComponent::FogBoxComponent()
{
    m_border = Vec2(2.0f, 2.0f);
    m_nearColor = Color::Grey();
    m_farColor = Color::Grey();
    m_near = 1.0f;
    m_far = 1.0f;
    m_unk40 = 0;
    m_unk44 = 0.0f;
}

void FogBoxComponent::Load(u32 mode)
{
    Aabb bounds(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
    bounds.Scale(m_actor->GetScale());
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    m_actor->AddToBounds(bounds);
}

void FogBoxComponent::Update(f32 time)
{
    Aabb bounds(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
    bounds.Scale(m_actor->GetScale());
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    m_actor->AddToBounds(bounds);
}

void FogBoxComponent::Draw(void* views)
{
    FogBox box(Aabb(reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMin()), reinterpret_cast<const Vec2&>(m_actor->GetBounds().GetMax())), m_nearColor, m_farColor, m_border, m_near, m_far, m_unk40, m_unk44);
    Singleton<GfxAdapter>::s_instance->m_fogBoxes.AddFogBox(box);
}

void FogBoxComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FogBoxComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

FogBoxComponent_Template::FogBoxComponent_Template() {}

}  // namespace engine
