#include "SpawnActorClip.h"

#include "Serializer.h"

namespace engine {

ClipPlayer* SpawnActorClip::CreatePlayer() { return new (MemoryId_Sequence) SpawnActorClipPlayer(this); }

void SpawnActorClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SpawnActorClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Clip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    serializer.SerializeString(NULL, m_name);
    serializer.SerializeVec3(NULL, m_position);
    serializer.SerializeObjectPath(NULL, m_parent);
}

SpawnActorClip::SpawnActorClip() : m_position(0.0f, 0.0f, 0.0f) {}

}  // namespace engine
