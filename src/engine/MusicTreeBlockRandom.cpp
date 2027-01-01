#include "MusicTreeBlockRandom.h"

#include <stdlib.h>

namespace engine {

// The last one is max - 1
static inline u32 GetRandom(u32 min, u32 max) { return u32(min + (max - min) * (rand() / 32768.0)); }

void MusicTreeBlockRandom::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeBlockRandom::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

MusicTreeBlockRandom::MusicTreeBlockRandom() : m_part(-1)
{
    m_remaining.clear();
    Reset();
}

void MusicTreeBlockRandom::Reset()
{
    Super::Reset();
    if (GetTemplate() && !GetTemplate()->m_isContinued)
    {
        m_part = -1;
        m_remaining.clear();
    }
}

void MusicTreeBlockRandom::Begin(const Vector<ActorInput>& inputs)
{
    if (m_part == -1)
    {
        m_part = GetFirst();
        if (m_part == -1)
            m_part = GetRandomPart();
    }
    Super::Begin(inputs);
}

void MusicTreeBlockRandom::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    MusicTreePart part;
    part.m_part = GetTemplate()->GetPart(m_part);
    m_part = GetRandomPart();
    result.m_part = part;
    result.m_isFinished = m_count > GetTemplate()->m_count;
}

u32 MusicTreeBlockRandom::GetRandomPart()
{
    if (!m_remaining.size())
    {
        for (u32 i = 0; i < GetTemplate()->m_parts.size(); ++i)
            m_remaining.push_back(i);
    }
    u32 at = GetRandom(0, m_remaining.size());
    u32 part = m_remaining[at];
    // Not the same part twice
    if (part == m_part)
    {
        at = (at + 1) % m_remaining.size();
        part = m_remaining[at];
    }
    m_remaining[at] = m_remaining[m_remaining.size() - 1];
    m_remaining.pop_back();
    return part;
}

void MusicTreeBlockRandom_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeBlockRandom_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

}  // namespace engine
