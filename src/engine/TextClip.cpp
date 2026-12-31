#include "TextClip.h"

#include "Serializer.h"

namespace engine {

void TextClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TextClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_text);
}

ClipPlayer* TextClip::CreatePlayer() { return new (MemoryId_Sequence) TextClipPlayer(this); }

}  // namespace engine
