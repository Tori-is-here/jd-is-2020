#include "GameplayEventClip.h"

#include "Serializer.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void GameplayEventClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void GameplayEventClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ClipWithActor::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    DescribeValue(serializer, 0);
    DescribeValue(serializer, 1);
    DescribeValue(serializer, 2);
    DescribeValue(serializer, 3);
    DescribeValue(serializer, 4);
    DescribeValue(serializer, 5);
    DescribeValue(serializer, 6);
    DescribeValue(serializer, 7);
    DescribeValue(serializer, 8);
    DescribeValue(serializer, 9);
    DescribeValue(serializer, 10);
    DescribeValue(serializer, 11);
    DescribeValue(serializer, 12);
    DescribeValue(serializer, 13);
    DescribeValue(serializer, 14);
    DescribeValue(serializer, 15);
    DescribeValue(serializer, 16);
    DescribeValue(serializer, 17);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumAttributes("[Browsable(false)]");
    DescribeValue(serializer, Type_Unk18);
    DescribeValue(serializer, Type_Unk19);
    serializer.EndEnum();
    serializer.SerializeString(NULL, m_text);
}

ClipPlayer* GameplayEventClip::CreatePlayer() { return new (MemoryId_Sequence) GameplayEventClipPlayer(this); }

}  // namespace engine
