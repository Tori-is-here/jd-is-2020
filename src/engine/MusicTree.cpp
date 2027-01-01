// SerializeMembers of a transition needs it
#pragma inline_max_size(400)

#include "MusicTree.h"

#include "Engine.h"

namespace engine {

// Destroys the nodes of a tree that are in one block. It is a class of its own because the game has
// this function before those of the transitions
template <class T>
class BlendTreeBlock {
public:
    static void Destroy(BlendTree<T>& tree);
};

template <class T>
void BlendTreeBlock<T>::Destroy(BlendTree<T>& tree)
{
    tree.DestroyNodesInBlock(tree.m_nodes, tree.m_transitions);
    u32 count = tree.m_branches.size();
    for (u32 i = 0; i < count; ++i)
    {
        typename BlendTree<T>::Branch& branch = tree.m_branches[i];
        tree.DestroyNodesInBlock(branch.m_nodes, branch.m_transitions);
    }
}

// In this file, unlike in those of the animation trees, these are a part of the functions that call them
template <>
inline const char* BlendTree<MusicTreeResult>::GetName() { return NULL; }

template <>
inline const char* BlendTreeBranch<MusicTreeResult>::GetName() { return NULL; }

template <>
inline const char* BlendTreeTransition<MusicTreeResult>::GetName() { return NULL; }

template <>
inline const char* BlendTreeTransition<MusicTreeResult>::GetTypeName() { return MakeTypeName(); }

template <>
inline const char* BlendTreeNode<MusicTreeResult>::GetTypeName() { return MakeTypeName(); }

template <>
inline const char* BlendTreeBranch<MusicTreeResult>::GetTypeName() { return MakeTypeName(); }

template <>
inline BlendTreeNode<MusicTreeResult>* BlendTree<MusicTreeResult>::FindNode(const StringId& name) { return FindNodeInline(name); }

template <>
inline void BlendTree<MusicTreeResult>::DestroyInBlock()
{
    BlendTreeBlock<MusicTreeResult>::Destroy(*this);
}

void MusicTree::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MusicTree::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void MusicTree_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    serializer.SerializeU32(NULL, m_music);
}

MusicTree_Template::MusicTree_Template() : m_music(0) { m_factory = &g_engine.m_unk80->m_musicTreeTemplateFactory; }

}  // namespace engine
