#include "ActorComponent.h"

#include "Actor.h"

namespace engine {

bbool ActorComponentTemplate::Load(bbool unk) { return 1; }

void ActorComponentTemplate::Unload(bbool unk) {}

ActorComponent::ActorComponent() : m_actor(NULL), m_template(NULL) {}

String8 ActorComponent::GetListenerName()
{
    String8 result;
    result.SetFormat("%s - %lu", m_actor->GetName().CStr(), GetClassId());
    return result;
}

ActorComponent::~ActorComponent() {}

void ActorComponent::SerializeMembers(Serializer& serializer, u32 flags) {}

void ActorComponentTemplate::SerializeMembers(Serializer& serializer, u32 flags) {}

}  // namespace engine
