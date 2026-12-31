#include "SoundSetClip.h"

#include "Serializer.h"

namespace engine {

void SoundSetClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundSetClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Clip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_channel));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk2, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk3, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk4, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk5, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk6, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk7, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_Unk8, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(SoundChannel_None, NULL);
    serializer.EndEnum();
    serializer.SerializeS32(NULL, m_stopsAtEnd);
    serializer.SerializeS32(NULL, m_isCounted);
}

ClipPlayer* SoundSetClip::CreatePlayer() { return new (MemoryId_Sequence) SoundSetClipPlayer(this); }

}  // namespace engine
