#include "TranslationClip.h"

#include "Serializer.h"

namespace engine {

void TranslationClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TranslationClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_x, flags);
    SerializeMember(serializer, m_y, flags);
    SerializeMember(serializer, m_z, flags);
}

ClipPlayer* TranslationClip::CreatePlayer() { return new (MemoryId_Sequence) TranslationClipPlayer(this); }

}  // namespace engine
