#include "FXClip.h"

#include "Serializer.h"

namespace engine {

void FXClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FXClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    FXBaseClip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_stopsAtOnce);
}

ClipPlayer* FXClip::CreatePlayer() { return new (MemoryId_Sequence) FXClipPlayer(this); }

FXClip::FXClip() : m_stopsAtOnce(0) {}

}  // namespace engine
