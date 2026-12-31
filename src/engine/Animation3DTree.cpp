#include "Animation3DTree.h"

#include "Engine.h"

namespace engine {

void Animation3DTree::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Animation3DTree::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void Animation3DTree::UpdateTransition(f32 time, const Vector<ActorInput>& inputs, Transition*& transition, Transition*& old, Vector<Transition>& transitions, Node* node, u32& blend, Animation3DTreeResult& result)
{
    Super::UpdateTransition(time, inputs, transition, old, transitions, node, blend, result);
    if (m_transition && (IsNodeFinished() || m_endsTransition))
    {
        m_endsTransition = 0;
        m_transition = NULL;
    }
}

void Animation3DTree_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

Animation3DTree_Template::Animation3DTree_Template() { m_factory = &g_engine.m_unk80->m_tree3DTemplateFactory; }

}  // namespace engine
