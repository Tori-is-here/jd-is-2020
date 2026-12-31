#include "ResourceSet.h"

#include "Engine.h"
#include "Texture.h"

namespace engine {

ResourceSet::ResourceSet() : m_id(u32(-1)), m_loadCount(0), m_isReady(0) {}

ResourceSet::~ResourceSet() {}

TextureReference ResourceSet::Load(u32 type, const ResourceKey& key)
{
    TextureReference result = GetResources()->GetReference(type, key);
    if (result.IsValid())
        AddReference(result);
    return result;
}

void ResourceSet::Add(const TextureReference& x)
{
    if (x.IsValid())
    {
        GetResources()->AddUser(x);
        AddReference(x);
    }
}

void ResourceSet::AddReference(const TextureReference& x)
{
    m_resources.push_back(x);
    for (u32 i = 0; i < m_loadCount; ++i)
        GetResources()->StartLoading(x);
    if (m_isReady)
    {
        if (x.Get())
            m_isReady = m_isReady & x.Get()->IsLoaded();
        if (!m_isReady)
            SetParentsNotReady();
    }
}

void ResourceSet::Remove(const TextureReference& x)
{
    TextureReference* end = m_resources.end();
    for (TextureReference* i = m_resources.begin(); i != end; ++i)
    {
        if (i->Get() == x.Get())
        {
            for (u32 n = 0; n < m_loadCount; ++n)
                GetResources()->StopLoading(x);
            GetResources()->ReleaseReference(x);
            m_resources.RemoveFast(i);
            break;
        }
    }
}

void ResourceSet::SetParentsNotReady()
{
    u32 count = m_parents.size();
    for (u32 i = 0; i < count; ++i)
    {
        ResourceSet* parent = GetResources()->GetSet(GetParent(i));
        parent->m_isReady = 0;
        parent->SetParentsNotReady();
    }
}

void ResourceSet::StartLoading()
{
    m_isReady = 1;
    ++m_loadCount;
    TextureReference* end = m_resources.end();
    for (TextureReference* i = m_resources.begin(); i != end; ++i)
    {
        GetResources()->StartLoading(*i);
        if (m_isReady && !i->Get()->IsLoaded())
            m_isReady = 0;
    }
    u32 count = m_children.size();
    for (u32 n = 0; n < count; ++n)
    {
        ResourceSet* child = GetResources()->GetSet(m_children[n]);
        child->StartLoading();
        if (m_isReady && !child->m_isReady)
            m_isReady = 0;
    }
}

void ResourceSet::StopLoading()
{
    --m_loadCount;
    TextureReference* end = m_resources.end();
    for (TextureReference* i = m_resources.begin(); i != end; ++i)
        GetResources()->StopLoading(*i);
    u32 count = m_children.size();
    for (u32 i = 0; i < count; ++i)
        GetResources()->GetSet(m_children[i])->StopLoading();
    if (m_isReady && !m_loadCount)
        m_isReady = 0;
}

void ResourceSet::UpdateReady()
{
    if (!m_loadCount)
        return;
    if (m_isReady)
        return;
    m_isReady = 1;
    TextureReference* end = m_resources.end();
    for (TextureReference* i = m_resources.begin(); i != end; ++i)
    {
        Resource* x = i->Get();
        if (x->GetState() || !x->IsLoaded() || !x->HasLoadingUsers())
        {
            m_isReady = 0;
            break;
        }
    }
    u32 count = m_children.size();
    for (u32 i = 0; i < count; ++i)
    {
        ResourceSet* child = GetResources()->GetSet(m_children[i]);
        child->UpdateReady();
        if (!child->m_isReady)
        {
            m_isReady = 0;
            break;
        }
    }
}

void ResourceSet::AddChild(ResourceSet* child)
{
    m_children.push_back(child->GetId());
    child->m_parents.push_back(GetId());
    for (u32 i = 0; i < m_loadCount; ++i)
        child->StartLoading();
    if (m_isReady)
    {
        m_isReady = m_isReady & child->m_isReady;
        if (!m_isReady)
            SetParentsNotReady();
    }
}

void ResourceSet::RemoveChild(ResourceSet* child)
{
    u32 index = GetChildren().Find(child->GetId());
    if (index != OneOrMany<u32>::c_notFound)
    {
        for (u32 i = 0; i < m_loadCount; ++i)
            child->StopLoading();
        m_children.RemoveFast(index);
    }
    u32 parent = child->GetParents().Find(GetId());
    if (parent != OneOrMany<u32>::c_notFound)
        child->m_parents.RemoveFast(parent);
}

void ResourceSet::RemoveParents()
{
    while (GetParents().size())
        GetResources()->GetSet(m_parents[0])->RemoveChild(this);
}

void ResourceSet::RemoveChildren()
{
    while (GetChildren().size())
        RemoveChild(GetResources()->GetSet(m_children[0]));
}

void ResourceSet::Clear()
{
    TextureReference* i = m_resources.begin();
    TextureReference* end = m_resources.end();
    for (; i != end; ++i)
    {
        for (u32 n = 0; n < m_loadCount; ++n)
            GetResources()->StopLoading(*i);
        GetResources()->ReleaseReference(*i);
    }
    u32 count = m_children.size();
    for (u32 n = 0; n < count; ++n)
    {
        ResourceSet* child = GetResources()->GetSet(m_children[n]);
        u32 index = child->m_parents.Find(GetId());
        if (index != OneOrMany<u32>::c_notFound)
        {
            for (u32 k = 0; k < m_loadCount; ++k)
                child->StopLoading();
            child->m_parents.RemoveFast(index);
        }
    }
    m_isReady = 0;
    m_resources.clear();
    m_children.clear();
}

}  // namespace engine
