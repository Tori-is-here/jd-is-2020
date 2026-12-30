#include "MaterialGraphicUVScrollClip.h"

#include "Serializer.h"

namespace engine {

void MaterialGraphicUVScrollClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialGraphicUVScrollClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeMember(serializer, m_speedX, flags);
    SerializeMember(serializer, m_speedY, flags);
}

ClipPlayer* MaterialGraphicUVScrollClip::CreatePlayer() { return new (MemoryId_Sequence) MaterialGraphicUVScrollClipPlayer(this); }

}  // namespace engine
