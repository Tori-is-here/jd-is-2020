#include "ScaleClip.h"

#include "Serializer.h"

namespace engine {

void ScaleClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ScaleClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SizeClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

ClipPlayer* ScaleClip::CreatePlayer() { return new (MemoryId_Sequence) ScaleClipPlayer(this); }

void SizeClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SizeClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_x, flags);
    SerializeMember(serializer, m_y, flags);
}

ClipPlayer* SizeClip::CreatePlayer() { return new (MemoryId_Sequence) SizeClipPlayer(this); }

}  // namespace engine
