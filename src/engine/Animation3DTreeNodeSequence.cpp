#include "Animation3DTreeNodeSequence.h"

#include <stdlib.h>

namespace engine {

void Animation3DTreeNodeSequence::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DTreeNodeSequence::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void Animation3DTreeNodeSequence::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<Animation3DTreeResult>*>& nodes) const
{
    if (m_index != -1)
        m_nodes[m_index]->Collect(inputs, nodes);
    Super::Collect(inputs, nodes);
}

void Animation3DTreeNodeSequence::MakeResult(f32 time, const Vector<ActorInput>& inputs, Animation3DTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    if (m_nodes.size() && m_index < m_nodes.size())
    {
        m_nodes[m_index]->MakeResult(time, inputs, result);
        if (result.m_isFinished)
        {
            u32 next = m_index + 1;
            if (next < m_nodes.size())
            {
                SetNode(inputs, next);
                result.m_isFinished = 0;
            }
            else
            {
                ++m_loop;
                if (m_loops == -1 || m_loop <= m_loops)
                {
                    SetNode(inputs, 0);
                    result.m_isFinished = 0;
                }
            }
        }
    }
}

void Animation3DTreeNodeSequence::SetNode(const Vector<ActorInput>& inputs, u32 index)
{
    if (index < m_nodes.size())
    {
        m_index = index;
        if (m_nodes[index])
            m_nodes[index]->Begin(inputs);
    }
}

void Animation3DTreeNodeSequence::Begin(const Vector<ActorInput>& inputs)
{
    SetNode(inputs, 0);
    if (GetTemplate()->m_isRandom)
    {
        u32 max = GetTemplate()->m_maxLoops;
        u32 min = GetTemplate()->m_minLoops;
        m_loops = u32(min + (max + 1 - min) * (rand() / 32768.0));
    }
    else
        m_loops = GetTemplate()->m_loops;
    m_loop = 0;
}

void Animation3DTreeNodeSequence::Unk3C()
{
    if (m_index != -1 && m_index < m_nodes.size() && m_nodes[m_index])
        m_nodes[m_index]->Unk3C();
}

void Animation3DTreeNodeSequence_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DTreeNodeSequence_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_loops);
    serializer.SerializeS32(NULL, m_isRandom);
    serializer.SerializeU32(NULL, m_maxLoops);
    serializer.SerializeU32(NULL, m_minLoops);
}

}  // namespace engine
