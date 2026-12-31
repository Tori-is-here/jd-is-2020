#include "MusicControllerComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "GameEvent.h"
#include "Serializer.h"

namespace engine {

void MusicControllerComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicControllerComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

MusicControllerComponent::MusicControllerComponent() : m_music(-1), m_isChanged(0) {}

MusicControllerComponent::~MusicControllerComponent() {}

void MusicControllerComponent::Load(u32 mode)
{
    m_music = GetTemplate()->m_music;
    m_volume = GetTemplate()->m_volume;
    m_inputs.resize(GetTemplate()->m_inputs.size());
    for (u32 i = 0; i < m_inputs.size(); ++i)
    {
        ActorInput& input = m_inputs[i];
        const ActorInput::Description& description = GetTemplate()->m_inputs[i];
        input.Init(description);
    }
    m_actor->AddListener(EventSetFloatInput::c_id, this);
    m_actor->AddListener(EventSetUintInput::c_id, this);
}

void MusicControllerComponent::ReceiveEvent(GameEvent* event)
{
    m_isChanged = 0;
    if (EventSetFloatInput* input = DynamicCast<EventSetFloatInput>(event, EventSetFloatInput::c_id))
    {
        SetInput(input->GetName(), input->GetValue());
        m_isChanged = 1;
    }
    else if (EventSetUintInput* input = DynamicCast<EventSetUintInput>(event, EventSetUintInput::c_id))
    {
        SetInput(input->GetName(), input->GetValue());
        m_isChanged = 1;
    }
}

void MusicControllerComponent::Update(f32 time)
{
    if (m_isChanged && m_volume.IsUsed())
    {
        f64 volume = m_volume.Get(m_inputs, 0.0f, time);
        Singleton<SoundManager>::s_instance->SetMusicVolume(m_music, volume);
        m_isChanged = 0;
    }
}

}  // namespace engine
