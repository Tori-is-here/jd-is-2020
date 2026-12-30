#include "ColorClip.h"

#include "Serializer.h"

namespace engine {

void ColorClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ColorClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_red, flags);
    SerializeMember(serializer, m_green, flags);
    SerializeMember(serializer, m_blue, flags);
}

ClipPlayer* ColorClip::CreatePlayer() { return new (MemoryId_Sequence) ColorClipPlayer(this); }

}  // namespace engine
