#include "AnimTreeNodeBranchTransition.h"

namespace engine {

void AnimTreeNodeBranchTransition::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodeBranchTransition::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

AnimTreeNodeBranchTransition::AnimTreeNodeBranchTransition() {}

void AnimTreeNodeBranchTransition::MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    if (m_index < m_nodes.size() - 1 && result.m_isFinished)
    {
        SetNode(inputs, m_index + 1, 0);
        result.m_isFinished = 0;
    }
}

void AnimTreeNodeBranchTransition::Begin(const Vector<ActorInput>& inputs)
{
    SetNode(inputs, 0, 1);
    Super::Begin(inputs);
}

void AnimTreeNodeBranchTransition::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const
{
    if (m_index != -1)
        m_nodes[m_index]->Collect(inputs, nodes);
    nodes.push_back(this);
}

void AnimTreeNodeBranchTransition_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodeBranchTransition_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

}  // namespace engine
