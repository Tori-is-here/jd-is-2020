#include "AnimTree.h"

#include "Engine.h"

namespace engine {

void AnimTree::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void AnimTree::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void AnimTree::UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, AnimTreeResult& result)
{
    Super::UpdateTransition(time, inputs, transition, old, transitions, node, blend, result);
    if (transition && result.m_isFinished)
        transition = NULL;
}

void AnimTree_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

AnimTree_Template::AnimTree_Template() { m_factory = &g_engine.m_unk80->m_treeTemplateFactory; }

}  // namespace engine
