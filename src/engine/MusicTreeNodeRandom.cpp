#include "MusicTreeNodeRandom.h"

#include <stdlib.h>

namespace engine {

// The last one is max - 1
static inline u32 GetRandom(u32 min, u32 max) { return u32(min + (max - min) * (rand() / 32768.0)); }

void MusicTreeNodeRandom_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodeRandom_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isLooped);
    serializer.SerializeU32(NULL, m_first);
    serializer.SerializeU32(NULL, m_unk58);
}

void MusicTreeNodeRandom::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTreeNodeRandom::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void MusicTreeNodeRandom::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<MusicTreeResult>*>& nodes) const
{
    if (m_index != -1)
        m_nodes[m_index]->Collect(inputs, nodes);
    Super::Collect(inputs, nodes);
}

void MusicTreeNodeRandom::DestroyInBlock()
{
    Super::DestroyInBlock();
    m_result.Free();
}

void MusicTreeNodeRandom::MakeResult(f32 time, const Vector<ActorInput>& inputs, MusicTreeResult& result)
{
    if (m_isStarted)
    {
        u32 next = -1;
        if (m_remaining.size())
        {
            u32 at = GetRandom(0, m_remaining.size());
            next = m_remaining.begin().m_p[at];
            m_remaining.erase(m_remaining.begin() + at);
            if (!m_remaining.size() && GetTemplate()->m_isLooped)
                FillRemaining();
        }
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

void MusicTreeNodeRandom::SetNode(const Vector<ActorInput>& inputs, u32 index)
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

void MusicTreeNodeRandom::Begin(const Vector<ActorInput>& inputs)
{
    m_isStarted = 0;
    u32 first = GetTemplate()->m_first;
    FillRemaining();
    if (first == -1)
    {
        u32 at = GetRandom(0, m_remaining.size());
        first = m_remaining.begin().m_p[at];
        m_remaining.erase(m_remaining.begin() + at);
        if (!m_remaining.size() && GetTemplate()->m_isLooped)
            FillRemaining();
        m_index = first;
    }
    else
        m_index = first;
}

void MusicTreeNodeRandom::FillRemaining()
{
    m_remaining.clear();
    u32 count = m_nodes.size();
    if (GetTemplate()->m_first != -1)
    {
        for (u32 i = 1; i < count; ++i)
        {
            if (count == 1 || (count > 1 && m_index != i))
                m_remaining.push_back(i);
        }
    }
    else
    {
        for (u32 i = 0; i < count; ++i)
        {
            if (count == 1 || (count > 1 && m_index != i))
                m_remaining.push_back(i);
        }
    }
}

void MusicTreeNodeRandom::Unk3C()
{
    if (m_index != -1 && m_index < m_nodes.size() && m_nodes[m_index])
        m_nodes[m_index]->Unk3C();
}

}  // namespace engine
