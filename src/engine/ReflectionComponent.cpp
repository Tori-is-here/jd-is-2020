#include "ReflectionComponent.h"

#include "Aabb.h"
#include "Actor.h"
#include "Engine.h"
#include "Serializer.h"

namespace engine {

void ReflectionComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ReflectionComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

ReflectionComponent_Template::ReflectionComponent_Template() {}

void ReflectionComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

// Merged with the same function of AfterFxComponent, which is not linked yet
__declspec(weak) void ReflectionComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

ReflectionComponent::ReflectionComponent() {}

void ReflectionComponent::Load(u32 mode) { UpdateBounds(); }

void ReflectionComponent::Update(f32 time) { UpdateBounds(); }

void ReflectionComponent::Draw(void* views)
{
    f32 height = m_actor->GetPosition().m_y;
    const Vector<View*>& list = *static_cast<const Vector<View*>*>(views);
    for (View* const* i = list.begin(); i != list.end(); ++i)
    {
        View* view = *i;
        if (view && view->GetCamera())
        {
            Reflection reflection;
            reflection.m_height = height;
            f32 depth = m_actor->GetPosition().m_z;
            reflection.m_depth = depth;
            reflection.m_frame = g_engine.m_frame;
            view->SetReflection(reflection);
        }
    }
}

void ReflectionComponent::UpdateBounds()
{
    const Vec2& scale = m_actor->GetScale();
    Aabb bounds(Vec2(-0.5f, -0.5f), Vec2(0.5f, 0.5f));
    bounds.Scale(scale);
    bounds.Move(reinterpret_cast<const Vec2&>(m_actor->GetPosition()));
    m_actor->AddToBounds(bounds);
}

}  // namespace engine
