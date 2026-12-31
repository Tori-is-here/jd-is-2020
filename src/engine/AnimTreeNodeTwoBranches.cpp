#include "AnimTreeNodeTwoBranches.h"

namespace engine {

void AnimTreeNodeTwoBranches::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodeTwoBranches::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

AnimTreeNodeTwoBranches::AnimTreeNodeTwoBranches() : m_branch(-1), m_transition(-1) {}

void AnimTreeNodeTwoBranches::Init(BlendTreeInitContext<AnimTreeResult>& context, const BlendTreeNodeTemplate<AnimTreeResult>* x) { Super::Init(context, x); }

void AnimTreeNodeTwoBranches::DestroyInBlock()
{
    Super::DestroyInBlock();
    m_transitionResult.Free();
}

void AnimTreeNodeTwoBranches::MakeResult(f32 time, const Vector<ActorInput>& inputs, AnimTreeResult& result)
{
    u32 old = m_branch;
    Choose(inputs, old == -1);
    AnimTreeResult& transitionResult = m_transitionResult;
    transitionResult.Clear();
    if (old != -1 && old != m_branch)
    {
        if (m_transition != -1)
        {
            m_nodes[m_transition]->MakeResult(0.0f, inputs, transitionResult);
            f32 returnPosition = GetTemplate()->m_returnPosition;
            if (m_transitionResult.m_position < returnPosition)
            {
                SetNode(inputs, m_branch, 0);
                m_transition = -1;
            }
            else
            {
                m_transition = old + c_branchCount;
                SetNode(inputs, m_transition, 0);
            }
        }
        else
        {
            m_transition = old + c_branchCount;
            SetNode(inputs, m_transition, 1);
        }
    }
    else if (m_transition != -1)
    {
        m_nodes[m_transition]->MakeResult(0.0f, inputs, transitionResult);
        if (m_transitionResult.m_isFinished)
        {
            SetNode(inputs, m_branch, 1);
            m_transition = -1;
        }
    }
    Update(time, inputs, result);
    result.m_nodes.push_back(this);
}

void AnimTreeNodeTwoBranches::Choose(const Vector<ActorInput>& inputs, bbool isInstant)
{
    m_branch = -1;
    Vector<Branch>::Iterator i = m_branches.begin();
    u32 index = 0;
    for (; i != m_branches.end() && m_branch == -1; ++i, ++index)
    {
        m_branch = index;
        Branch& branch = *i;
        for (Vector<InputCriterion>::Iterator j = branch.m_criteria.begin(); j != branch.m_criteria.end(); ++j)
        {
            if (!j->IsMet(inputs))
            {
                m_branch = -1;
                break;
            }
        }
    }
    if (m_branch != -1 && isInstant)
        SetNode(inputs, m_branch, isInstant);
}

void AnimTreeNodeTwoBranches::Unk3C()
{
    m_branch = -1;
    m_transition = -1;
}

void AnimTreeNodeTwoBranches_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTreeNodeTwoBranches_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_returnPosition);
}

AnimTreeNodeTwoBranches_Template::AnimTreeNodeTwoBranches_Template() : m_returnPosition(0.5f) {}

}  // namespace engine
