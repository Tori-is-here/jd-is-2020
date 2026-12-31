#include "ResourceLoaders.h"

#include "Engine.h"
#include "Function.h"

namespace engine {

static bbool IsFile(const Resource* x) { return x->GetKey().m_isFile; }

static bbool IsOnline(const Resource* x) { return !x->GetKey().m_isFile; }

ResourceLoaders::ResourceLoaders()
{
    ResourceLoaderSettings disc;
    disc.m_thread = 16;
    disc.m_isSorted = g_engine.m_packs->GetCount() != 0;
    disc.m_isDisc = 1;
    disc.m_accepts = IsFile;
    m_loaders.push_back(new (Allocate(sizeof(ResourceLoader), MemoryId_World)) ResourceLoader(disc));
    ResourceLoaderSettings online;
    online.m_thread = 17;
    online.m_isSorted = 0;
    online.m_isDisc = 0;
    online.m_accepts = IsOnline;
    m_loaders.push_back(new (Allocate(sizeof(ResourceLoader), MemoryId_World)) ResourceLoader(online));
}

ResourceLoaders::~ResourceLoaders()
{
    VectorBase<ResourceLoader*>::Iterator end = m_loaders.end();
    for (VectorBase<ResourceLoader*>::Iterator i = m_loaders.begin(); i != end; ++i)
        delete *i;
    m_loaders.clear();
}

void ResourceLoaders::Init() { ForEach(m_loaders.begin(), m_loaders.end(), CallMember(&ResourceLoader::Start)); }

void ResourceLoaders::Shutdown(bbool now)
{
    VectorBase<ResourceLoader*>::Iterator end = m_loaders.end();
    for (VectorBase<ResourceLoader*>::Iterator i = m_loaders.begin(); i != end; ++i)
        (*i)->Stop(now);
}

void ResourceLoaders::Load(Resource* x)
{
    ResourceLoader* loader = Find(x);
    if (loader)
        loader->Load(x);
}

void ResourceLoaders::Unload(Resource* x)
{
    ResourceLoader* loader = Find(x);
    if (loader)
        loader->Unload(x);
}

void ResourceLoaders::Update() { ForEach(m_loaders.begin(), m_loaders.end(), CallMember(&ResourceLoader::Update)); }

ResourceLoader* ResourceLoaders::Find(Resource* x)
{
    VectorBase<ResourceLoader*>::Iterator i =
        FindFirst(m_loaders.begin(), m_loaders.end(), BindArgument(CallMember(&ResourceLoader::Accepts), x));
    return i != m_loaders.end() ? *i : NULL;
}

}  // namespace engine
