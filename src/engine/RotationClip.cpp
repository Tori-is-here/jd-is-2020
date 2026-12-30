#include "RotationClip.h"

#include "Serializer.h"

namespace engine {

void RotationClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void RotationClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
        SerializeMember(serializer, m_z, flags);
    serializer.EndCondition();
    SerializeMember(serializer, m_x, flags);
    SerializeMember(serializer, m_y, flags);
    SerializeMember(serializer, m_z, flags);
}

ClipPlayer* RotationClip::CreatePlayer() { return new (MemoryId_Sequence) RotationClipPlayer(this); }

RotationClip::RotationClip() {}

}  // namespace engine
