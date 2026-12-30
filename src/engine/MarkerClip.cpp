#include "MarkerClip.h"

#include "Serializer.h"

namespace engine {

void MarkerClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MarkerClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Clip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeString(NULL, m_name);
}

ClipPlayer* MarkerClip::CreatePlayer() { return new (MemoryId_Sequence) MarkerClipPlayer(this); }

}  // namespace engine
