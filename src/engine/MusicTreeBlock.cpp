#include "MusicTreeBlock.h"

#include <stdlib.h>

namespace engine {

// The last one is max - 1
static inline u32 GetRandom(u32 min, u32 max) { return u32(min + (max - min) * (rand() / 32768.0)); }

void MusicTreeBlock::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeBlock::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

MusicTreeBlock::MusicTreeBlock() : m_isKept(1), m_count(0), m_first(-1)
{
    Reset();
}

void MusicTreeBlock::Begin(const Vector<ActorInput>& inputs)
{
    m_count = 0;
}

bbool MusicTreeBlock::IsValid()
{
    if (!GetTemplate()->m_count)
        return 0;
    u32 first = GetTemplate()->GetFirst();
    if (first != -1)
    {
        if (first & 0x80000000)
        {
            switch (first)
            {
            case MusicTreeBlock_Template::First_Random:
            case MusicTreeBlock_Template::First_Next:
            case MusicTreeBlock_Template::First_Unk3:
                break;
            default:
                return 0;
            }
        }
        else if (first > GetTemplate()->m_parts.size())
            return 0;
    }
    return Super::IsValid();
}

void MusicTreeBlock::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    ++m_count;
    if (m_count > GetTemplate()->m_count && GetTemplate()->m_isPlayedOnce)
        m_isKept = 0;
    result.m_isKept = m_isKept;
}

void MusicTreeBlock::Reset()
{
    m_isKept = 1;
    m_count = 0;
}

u32 MusicTreeBlock::GetFirst()
{
    u32 first = GetTemplate()->GetFirst();
    if (first & 0x80000000)
    {
        switch (first)
        {
        case MusicTreeBlock_Template::First_Next:
            if (m_first == -1)
                m_first = 0;
            return m_first++ % GetTemplate()->m_parts.size();
        case MusicTreeBlock_Template::First_Random:
            m_first = GetRandomPart();
            return m_first;
        }
    }
    return first;
}

u32 MusicTreeBlock::GetRandomPart()
{
    if (!m_remaining.size())
    {
        for (u32 i = 0; i < GetTemplate()->m_parts.size(); ++i)
            m_remaining.push_back(i);
    }
    u32 at = GetRandom(0, m_remaining.size());
    u32 part = m_remaining[at];
    // Not the same part twice
    if (part == m_first)
    {
        at = (at + 1) % m_remaining.size();
        part = m_remaining[at];
    }
    m_remaining[at] = m_remaining[m_remaining.size() - 1];
    m_remaining.pop_back();
    return part;
}

void MusicTreeBlock_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeBlock_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isPlayedOnce);
    serializer.SerializeU32(NULL, m_count);
    serializer.SerializeU32(NULL, m_first);
    SerializeIds(serializer, m_parts);
    serializer.SerializeS32(NULL, m_isContinued);
}

MusicTreeBlock_Template::MusicTreeBlock_Template() : m_isPlayedOnce(0), m_count(0), m_first(First_None), m_isContinued(0) {}

}  // namespace engine
