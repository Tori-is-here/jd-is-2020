#include "FixedCameraComponent.h"

#include "Actor.h"
#include "Serializer.h"

namespace engine {

void FixedCameraComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FixedCameraComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    BaseCameraComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
        serializer.SerializeVec3(NULL, m_offset);
    serializer.EndCondition();
}

void FixedCameraComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FixedCameraComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    BaseCameraComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void FixedCameraComponent::GetView(CameraView& view)
{
    view.m_distance = m_offset.m_z;
    view.m_position = m_actor->GetPosition() + m_offset;
}

void FixedCameraComponent::Load(u32 mode) { m_actor->AddListener(EventTrigger::c_id, this); }

void FixedCameraComponent::ReceiveEvent(GameEvent* event)
{
    EventTrigger* trigger = DynamicCast<EventTrigger>(event, EventTrigger::c_id);
    if (trigger)
        SetEnabled(trigger->IsStart());
}

void FixedCameraComponent::Send(GameEvent* event) { m_actor->Send(event); }

}  // namespace engine
