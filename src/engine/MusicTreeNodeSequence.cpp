#include "MusicTreeNodeSequence.h"

namespace engine {

void MusicTreeNodeSequence_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodeSequence_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_first);
    serializer.SerializeS32(NULL, m_isLooped);
    serializer.SerializeS32(NULL, m_isFirstPlayedOnce);
    serializer.SerializeU32(NULL, m_unk5C);
}

void MusicTreeNodeSequence::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodeSequence::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void MusicTreeNodeSequence::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<MusicTreeResult>*>& nodes) const
{
    if (m_index != -1)
        m_nodes[m_index]->Collect(inputs, nodes);
    Super::Collect(inputs, nodes);
}

void MusicTreeNodeSequence::DestroyInBlock()
{
    Super::DestroyInBlock();
    m_result.Free();
}

void MusicTreeNodeSequence::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    if (m_isStarted)
    {
        u32 next = m_index + 1;
        if (GetTemplate()->m_isLooped)
        {
            next %= m_nodes.size();
            if (GetTemplate()->m_isFirstPlayedOnce && next == 0)
                ++next;
        }
        else if (next >= m_nodes.size())
            next = -1;
        SetNode(inputs, next);
    }
    else
    {
        SetNode(inputs, m_index);
        m_isStarted = 1;
    }
    m_result.Clear();
    if (m_index != -1)
    {
        m_nodes[m_index]->MakeResult(time, inputs, m_result);
        result.Append(m_result, 0.0f, 0, 0);
    }
    if (m_index != -1)
        result.m_isFinished = 0;
    else
        result.m_isFinished = 1;
    Super::MakeResult(time, inputs, result);
}

void MusicTreeNodeSequence::SetNode(const Vector<ActorInput>& inputs, u32 index)
{
    if (index < m_nodes.size())
    {
        m_index = index;
        if (m_nodes[index])
            m_nodes[index]->Begin(inputs);
    }
    else
        m_index = -1;
}

void MusicTreeNodeSequence::Begin(const Vector<ActorInput>& inputs)
{
    m_isStarted = 0;
    u32 first = GetTemplate()->m_first;
    if (GetTemplate()->m_isFirstPlayedOnce && m_nodes.size() <= 1)
        return;
    if (first == -1)
        SetNode(inputs, 0);
    else
        SetNode(inputs, first);
}

void MusicTreeNodeSequence::Unk3C()
{
    if (m_index != -1 && m_index < m_nodes.size() && m_nodes[m_index])
        m_nodes[m_index]->Unk3C();
}

}  // namespace engine
