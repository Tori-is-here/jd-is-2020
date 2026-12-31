#include "LinkManager.h"

// The default is 8. The copies of the lists are inlined one step deeper in the
// game
#pragma inline_depth(9)

namespace engine {

void LinkManager::Add(const ObjectReference& parent, const ObjectReference& child)
{
    AddChild(parent, child);
    AddParent(parent, child);
}

void LinkManager::AddChild(const ObjectReference& parent, const ObjectReference& child)
{
    Links::Iterator i = m_children.Find(parent);
    if (i == m_children.GetEnd())
        m_children.Add(parent, Vector<ObjectReference>());
    m_children.Get(parent).push_back(child);
}

void LinkManager::AddParent(const ObjectReference& parent, const ObjectReference& child)
{
    Links::Iterator i = m_parents.Find(child);
    if (i == m_parents.GetEnd())
        m_parents.Add(child, Vector<ObjectReference>());
    m_parents.Get(child).push_back(parent);
}

static inline s32 GetIndex(const Vector<ObjectReference>& references, const ObjectReference& reference)
{
    for (u32 i = 0; i < references.size(); ++i)
    {
        if (references[i] == reference)
            return i;
    }
    return -1;
}

// The game never calls this
void LinkManager::RemoveChild(const ObjectReference& parent, const ObjectReference& child)
{
    Vector<ObjectReference>& children = m_children.Get(parent);
    s32 index = GetIndex(children, child);
    if (children.size() > 1)
    {
        children[index] = children.back();
        children.pop_back();
    }
    else
        m_children.Remove(parent);
}

void LinkManager::RemoveParent(const ObjectReference& parent, const ObjectReference& child)
{
    Vector<ObjectReference>& parents = m_parents.Get(child);
    s32 index = GetIndex(parents, parent);
    if (parents.size() > 1)
    {
        parents[index] = parents.back();
        parents.pop_back();
    }
    else
        m_parents.Remove(child);
}

void LinkManager::Remove(const ObjectReference& parent)
{
    Vector<ObjectReference>* children = GetChildren(parent);
    if (children)
    {
        for (u32 i = 0; i < children->size(); ++i)
            RemoveParent(parent, (*children)[i]);
        m_children.Remove(parent);
    }
}

Vector<ObjectReference>* LinkManager::GetChildren(const ObjectReference& parent)
{
    Links::Iterator i = m_children.Find(parent);
    if (i != m_children.GetEnd())
        return &i->m_second;
    return NULL;
}

}  // namespace engine