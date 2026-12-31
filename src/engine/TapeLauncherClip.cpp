#include "TapeLauncherClip.h"

#include "Serializer.h"

namespace engine {

void TapeLauncherClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TapeLauncherClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.BeginEnum(NULL, m_action);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Action_Play, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Action_Stop, NULL);
    serializer.EndEnum();
    serializer.SerializeId(NULL, m_label);
}

ClipPlayer* TapeLauncherClip::CreatePlayer() { return new (MemoryId_Sequence) TapeLauncherClipPlayer(this); }

}  // namespace engine
