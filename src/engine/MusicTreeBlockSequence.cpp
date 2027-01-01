#include "MusicTreeBlockSequence.h"

namespace engine {

void MusicTreeBlockSequence::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeBlockSequence::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

MusicTreeBlockSequence::MusicTreeBlockSequence() : m_part(-1)
{
    Reset();
}

void MusicTreeBlockSequence::Reset()
{
    Super::Reset();
    if (GetTemplate() && !GetTemplate()->m_isContinued)
        m_part = -1;
}

void MusicTreeBlockSequence::Begin(const Vector<ActorInput>& inputs)
{
    if (m_part == -1)
    {
        u32 first = GetFirst();
        m_part = first == -1 ? 0 : first;
    }
    Super::Begin(inputs);
}

void MusicTreeBlockSequence::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    MusicTreePart part;
    part.m_part = GetTemplate()->GetPart(m_part);
    m_part = (m_part + 1) % GetTemplate()->m_parts.size();
    result.m_part = part;
    result.m_isFinished = m_count > GetTemplate()->m_count;
}

void MusicTreeBlockSequence_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeBlockSequence_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

}  // namespace engine
