#ifndef ENGINE_BLEND_TREE_NODE_BLEND_H
#define ENGINE_BLEND_TREE_NODE_BLEND_H

#include "BlendTree.h"

namespace engine {

template <class T>
class BlendTreeNodeBlend_Template : public BlendTreeNodeTemplate<T> {
public:
    typedef BlendTreeNodeTemplate<T> Super;
    typedef BlendTreeTransitionTemplate<T> Transition;

    static const u32 c_id = 0x422981DB;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    static const char* GetClassName();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    BlendTreeNodeBlend_Template();
    virtual ~BlendTreeNodeBlend_Template();
    virtual void Load(Map<StringId, BlendTreeNodeTemplate<T>*>& nodes);
    virtual u32 GetMaxNodeCount();
    virtual void AddFrom(const Transition* x);
    virtual void AddTo(const Transition* x);
    virtual void Unload();

    Vector<BlendTreeNodeTemplate<T>*> m_nodes;
    bbool m_isChosenOnce;  // for the classes that choose one of the nodes
};

// Has other nodes under it
template <class T>
class BlendTreeNodeBlend : public BlendTreeNode<T> {
public:
    typedef BlendTreeNode<T> Super;

    static const u32 c_id = 0x257D918B;

    static bbool IsClassId(u32 id)
    {
        if (id == c_id)
            return 1;
        return Super::IsClassId(id);
    }

    static const char* GetClassName();

    BlendTreeNodeBlend();
    virtual ~BlendTreeNodeBlend();

    virtual u32 GetClassId() const { return c_id; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == c_id)
            return 1;
        return Super::IsClass(id);
    }
    virtual void SerializeMembers(Serializer& serializer, u32 flags);
    virtual void Build(const BlendTreeNodeTemplate<T>* x);
    virtual void Init(BlendTreeInitContext<T>& context, const BlendTreeNodeTemplate<T>* x);
    virtual void DestroyInBlock();
    virtual void Start(typename T::Context& context);
    virtual bbool IsValid();

    const BlendTreeNodeBlend_Template<T>* GetTemplate() const;

protected:
    Vector<BlendTreeNode<T>*> m_nodes;
};

template <class T>
BlendTreeNodeBlend_Template<T>::BlendTreeNodeBlend_Template() : m_isChosenOnce(0)
{
}

template <class T>
BlendTreeNodeBlend<T>::BlendTreeNodeBlend()
{
}

template <class T>
BlendTreeNodeBlend_Template<T>::~BlendTreeNodeBlend_Template()
{
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        delete m_nodes[i];
        m_nodes[i] = NULL;
    }
}

template <class T>
void BlendTreeNodeBlend_Template<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetClassName());
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, 0xC0))
        SerializeObjects(serializer, m_nodes, NULL, flags);
    serializer.EndCondition();
    serializer.SerializeS32(NULL, m_isChosenOnce);
}

template <class T>
void BlendTreeNodeBlend_Template<T>::Load(Map<StringId, BlendTreeNodeTemplate<T>*>& nodes)
{
    Super::Load(nodes);
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_nodes[i])
            m_nodes[i]->Load(nodes);
    }
}

template <class T>
u32 BlendTreeNodeBlend_Template<T>::GetMaxNodeCount()
{
    return 1000;
}

template <class T>
void BlendTreeNodeBlend_Template<T>::AddFrom(const Transition* x)
{
    Super::AddFrom(x);
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_nodes[i])
            m_nodes[i]->AddFrom(x);
    }
}

template <class T>
void BlendTreeNodeBlend_Template<T>::AddTo(const Transition* x)
{
    Super::AddTo(x);
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_nodes[i])
            m_nodes[i]->AddTo(x);
    }
}

template <class T>
void BlendTreeNodeBlend_Template<T>::Unload()
{
    Super::Unload();
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_nodes[i])
            m_nodes[i]->Unload();
    }
}

template <class T>
BlendTreeNodeBlend<T>::~BlendTreeNodeBlend()
{
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        delete m_nodes[i];
        m_nodes[i] = NULL;
    }
    m_nodes.clear();
}

template <class T>
void BlendTreeNodeBlend<T>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk1C(GetClassName());
    serializer.Unk0C(NULL);
    Super::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeObjects(serializer, m_nodes, NULL, flags);
}

template <class T>
void BlendTreeNodeBlend<T>::Build(const BlendTreeNodeTemplate<T>* x)
{
    Super::Build(x);
    const BlendTreeNodeBlend_Template<T>* blend = GetTemplate();
    u32 count = blend->m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        const BlendTreeNodeTemplate<T>* nodeTemplate = blend->m_nodes[i];
        BlendTreeNode<T>* node = nodeTemplate->CreateNode();
        node->Build(nodeTemplate);
        m_nodes.push_back(node);
    }
}

template <class T>
void BlendTreeNodeBlend<T>::Init(BlendTreeInitContext<T>& context, const BlendTreeNodeTemplate<T>* x)
{
    Super::Init(context, x);
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
        m_nodes[i]->Init(context, GetTemplate()->m_nodes[i]);
}

template <class T>
void BlendTreeNodeBlend<T>::DestroyInBlock()
{
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
        m_nodes[i]->DestroyInBlock();
}

template <class T>
void BlendTreeNodeBlend<T>::Start(typename T::Context& context)
{
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_nodes[i])
            m_nodes[i]->Start(context);
    }
}

template <class T>
bbool BlendTreeNodeBlend<T>::IsValid()
{
    u32 count = m_nodes.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_nodes[i])
        {
            if (m_nodes[i]->IsValid())
                continue;
        }
        return 0;
    }
    return 1;
}

template <class T>
const char* BlendTreeNodeBlend_Template<T>::GetClassName()
{
    return NULL;
}

template <class T>
const BlendTreeNodeBlend_Template<T>* BlendTreeNodeBlend<T>::GetTemplate() const
{
    return static_cast<const BlendTreeNodeBlend_Template<T>*>(this->m_template);
}

template <class T>
const char* BlendTreeNodeBlend<T>::GetClassName()
{
    return NULL;
}

}  // namespace engine

#endif  // ENGINE_BLEND_TREE_NODE_BLEND_H
