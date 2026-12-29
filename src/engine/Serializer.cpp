#include "Serializer.h"

namespace engine {

void Serializer::Reset()
{
    m_first = 1;
    m_size.Clear();
    m_memory.Clear();
}

bbool Serializer::BeginCondition(u32 flags, u32 condition)
{
    if (condition == Condition_Unk100)
    {
        if (m_flags & Flag_Unk10 || m_flags & Flag_Unk20)
            return 0;
        return flags & 0x40;
    }
    if (condition == Condition_Unk200)
        return m_flags & Flag_Unk10 ? 0 : flags & 0xC3;
    if (condition == Condition_Unk400)
        return m_flags & Flag_Unk10 ? flags & 0xC0 : 0;
    return (flags & condition) != 0;
}

void Serializer::BeginClass(u32 size, u32 alignment)
{
    if (!m_reading && m_first)
    {
        m_first = 0;
        m_size.Add(size, alignment);
    }
    if (m_flags & Flag_WriteSizes)
    {
        if (m_reading)
        {
            u32 read;
            SerializeU32("sizeof", read);
        }
        else
        {
            u32 written = size;
            SerializeU32("sizeof", written);
        }
    }
}

}  // namespace engine
