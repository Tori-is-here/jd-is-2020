#include "MusicTrackComponent.h"

#include "Actor.h"
#include "Scene.h"
#include "SceneData.h"
#include "Serializer.h"
#include "World.h"

namespace engine {

void MusicTrackComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTrackComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_data, flags);
}

MusicTrackComponent_Template::MusicTrackComponent_Template() {}

MusicTrackComponent_Template::~MusicTrackComponent_Template() {}

void MusicTrackComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTrackComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void MusicTrackComponent::Start()
{
    m_scene = m_actor->GetWorld()->GetFirstScene()->GetHandle().GetValue();
    Singleton<SceneDataManager>::s_instance->Add<MusicTrackData>(m_scene, GetTemplate()->GetData());
}

void MusicTrackComponent::Stop()
{
    u32 scene = m_scene;
    Singleton<SceneDataManager>::s_instance->Remove<MusicTrackData>(scene);
}

}  // namespace engine
