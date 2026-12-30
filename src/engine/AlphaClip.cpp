#include "AlphaClip.h"

#include "Serializer.h"

namespace engine {

void AlphaClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AlphaClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_alpha, flags);
}

ClipPlayer* AlphaClip::CreatePlayer() { return new (MemoryId_Sequence) AlphaClipPlayer(this); }

}  // namespace engine
