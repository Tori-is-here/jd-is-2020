#include "AnimTreeNodeRandomBranch.h"

#include <stdlib.h>

namespace engine {

void AnimTreeNodeRandomBranch::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodeRandomBranch::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

AnimTreeNodeRandomBranch::AnimTreeNodeRandomBranch() {}

// The last one is max - 1
static inline u32 GetRandom(u32 min, u32 max) { return u32(min + (max - min) * (rand() / 32768.0)); }

void AnimTreeNodeRandomBranch::Collect(const Vector<ActorInput>& inputs, Vector<const BlendTreeNode<AnimTreeResult>*>& nodes) const
{
    if (m_index != -1)
        m_nodes[m_index]->Collect(inputs, nodes);
    nodes.push_back(this);
}

void AnimTreeNodeRandomBranch::MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result)
{
    Super::MakeResult(time, inputs, result);
    u32 count = m_nodes.size();
    if (m_index < count && result.m_isFinished && GetTemplate()->m_isRepeated)
    {
        SetNode(inputs, GetRandom(0, count), 1);
        result.m_isFinished = 0;
    }
}

void AnimTreeNodeRandomBranch::Begin(const Vector<ActorInput>& inputs)
{
    SetNode(inputs, GetRandom(0, m_nodes.size()), 1);
    Super::Begin(inputs);
}

// Begin chooses
void AnimTreeNodeRandomBranch::Choose(const Vector<ActorInput>& inputs, bbool isInstant) {}

void AnimTreeNodeRandomBranch_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodeRandomBranch_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeS32(NULL, m_isRepeated);
}

}  // namespace engine
