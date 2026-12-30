#ifndef ENGINE_BLEND_TREE_H
#define ENGINE_BLEND_TREE_H

#include "ActorInput.h"
#include "Map.h"
#include "ObjectFactory.h"
#include "Serializer.h"
#include "StringId.h"
#include "Vector.h"

namespace engine {

class Path;
template <class T>
class BlendTree;
template <class T>
class BlendTreeNode;

// What the nodes need when the tree is made
template <class T>
struct BlendTreeInitContext {
    BlendTreeInitContext(Vector<ActorInput>& inputs, bbool inBlock)
    {
        m_inBlock = inBlock;
        m_inputs = &inputs;
    }

    Vector<ActorInput>* m_inputs;
    bbool m_inBlock;  // the nodes aren't allocated one by one
    Map<StringId, BlendTreeNode<T>*>* m_nodes;
};

// The part of a node that is the same for all trees that were made from a file
template <class T>
class BlendTreeNodeTemplate : public FactoryObject {
public:
    const StringId& GetName() const { return m_name; }

private:
    u8 m_unk4[8];
    StringId m_name;
};

// Something that makes a result, from others or by itself
template <class T>
class BlendTreeNode : public FactoryObject {
public:
    const StringId& GetName() const;

private:
    const BlendTreeNodeTemplate<T>* m_template;
};

// A node that is used on the way from one to another
template <class T>
struct BlendTreeTransition {
    const void* m_template;
    BlendTreeNode<T>* m_node;
    bbool m_inBlock;
};

template <class T>
class BlendTreeTemplate : public FactoryObject {
public:
    BlendTreeTemplate();
    virtual ~BlendTreeTemplate();

    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual bbool Load(const Path& path);
    virtual void Unload();

    u32 GetNodeCount() const { return m_nodes.size(); }
    const BlendTreeNodeTemplate<T>* GetNode(u32 i) const { return m_nodes[i]; }

protected:
    // A second tree whose result is added to the one of the first
    struct Branch {
        u8 m_unk0[0x30];
    };

    Vector<BlendTreeNodeTemplate<T>*> m_nodes;
    Vector<u8[0x58]> m_transitions;
    Vector<Branch> m_branches;
    Map<StringId, u32> m_unk28;
    u32 m_unk40;
    ObjectFactory* m_factory;
};

// Mixes what its nodes make. One of them is the current one, and there can be
// another one while it changes
template <class T>
class BlendTree : public FactoryObject {
public:
    struct Branch {
        Vector<BlendTreeNode<T>*> m_nodes;
        Vector<BlendTreeTransition<T> > m_transitions;
        Map<StringId, BlendTreeNode<T>*> m_map;
        BlendTreeNode<T>* m_current;
        u32 m_unk34;
        u32 m_unk38;
        u32 m_next;
        StringId m_name;
        u32 m_unk44;
        bbool m_started;
        u32 m_unk4C;
        T m_result;
    };

    BlendTree();
    virtual ~BlendTree();

    virtual bbool IsClass(u32 id) const;
    virtual u32 GetClassId() const;
    virtual void* Create() const;
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Update(f32 time, const Vector<ActorInput>& inputs);
    virtual bbool IsValid();
    virtual void UpdateTransition(const Vector<ActorInput>& inputs, void* transition, void* old, void* transitions, void* node, f32 time, u32& blend, T& result);

    // Makes the nodes that the template describes
    void Build(const BlendTreeTemplate<T>* x);
    void Init(BlendTreeInitContext<T>& context, const BlendTreeTemplate<T>* x);
    void Start(typename T::Context& context);

    const StringId& GetNodeName(u32 i) const;
    const T& GetResult() const;
    void SetNode(const StringId& name);

    u32 GetNodeCount() const { return m_nodes.size(); }
    bbool IsChanging() const { return m_transition != NULL; }
    bbool IsNodeFinished() const { return m_nodeResult.m_isFinished; }
    // Over how many frames the picture should change, or -1
    u32 GetBlend() const { return m_blend; }

protected:
    const BlendTreeTemplate<T>* m_template;
    Vector<BlendTreeNode<T>*> m_nodes;
    Map<StringId, BlendTreeNode<T>*> m_map;
    Vector<BlendTreeTransition<T> > m_transitions;
    Vector<Branch> m_branches;
    T m_nodeResult;
    T m_result;
    Vector<u32> m_unk94;
    Vector<u32> m_unkA0;
    BlendTreeNode<T>* m_current;
    void* m_unkB0;
    void* m_transition;
    u32 m_unkB8;
    StringId m_name;
    u32 m_blend;
    bbool m_restart;
    bbool m_unkC8;
    bbool m_inBlock;
};

template <class T>
const StringId& BlendTree<T>::GetNodeName(u32 i) const
{
    if (i < m_nodes.size())
        return m_nodes[i]->GetName();
    return reinterpret_cast<const StringId&>(StringId::s_invalid);
}

template <class T>
const T& BlendTree<T>::GetResult() const { return m_result; }

template <class T>
const StringId& BlendTreeNode<T>::GetName() const { return m_template->GetName(); }

}  // namespace engine

#endif  // ENGINE_BLEND_TREE_H
