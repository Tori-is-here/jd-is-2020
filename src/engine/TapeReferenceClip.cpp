#include "TapeReferenceClip.h"

#include <stdlib.h>

#include "SerializeMap.h"
#include "Serializer.h"

// The default is 8. This keeps copies of vectors out of line like in the game
#pragma inline_depth(7)

namespace engine {

void TapeReferenceClip::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TapeReferenceClip::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Clip::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializePath(NULL, m_path);
    SerializeMap(serializer, m_actors);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_loop));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Loop_None, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Loop_Repeat, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Loop_PingPong, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Loop_Reverse, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Loop_Unk4, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Loop_Unk5, NULL);
    serializer.EndEnum();
}

ClipPlayer* TapeReferenceClip::CreatePlayer() { return new (MemoryId_Sequence) TapeReferenceClipPlayer(this); }

s32 TapeReferenceClip::GetLength() const
{
    // Those play until something stops them
    if (m_loop == Loop_Unk4 || m_loop == Loop_Unk5)
        return 0x7FFFFFFF - (abs)(m_start);
    return m_length;
}

}  // namespace engine
