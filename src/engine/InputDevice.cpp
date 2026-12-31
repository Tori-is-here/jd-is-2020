#include "InputDevices.h"
#include "Serializer.h"
#include "Sort.h"

// One level less is inlined than elsewhere, probably because the game has one
// more small function somewhere
#pragma inline_depth(7)

namespace engine {

void InputControl::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputControl::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_control);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_query));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Query_0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Query_1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Query_2, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Query_3, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Query_4, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Query_5, NULL);
    serializer.EndEnum();
    SerializeVector(serializer, m_values, flags);
}

void InputCombination::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 8);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputCombination::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_id);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_2, NULL);
    serializer.EndEnum();
    serializer.SerializeS32(NULL, m_time);
    SerializeVector(serializer, m_controls, flags);
    serializer.SerializeId(NULL, m_result);
}

// The game never calls this
void SetCount(Vector<u64>& times, u32 count) { times.resize(count); }

struct IsIdLess {
    bbool operator()(const u32& a, const u32& b) const { return a < b; }
};

// The game never calls this
void SortIds(Vector<u32>& ids) { Sort(ids.begin(), ids.end(), IsIdLess()); }

void InputDevice::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void InputDevice::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    SerializeVector(serializer, m_controls, flags);
    SerializeVector(serializer, m_combinations, flags);
}

}  // namespace engine
