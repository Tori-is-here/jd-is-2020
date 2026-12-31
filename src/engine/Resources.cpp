#include "Resources.h"

#include "Engine.h"
#include "Resource.h"
#include "ResourceSet.h"
#include "Texture.h"

namespace engine {

// How long a resource without users is kept, in seconds
static const f32 c_unloadTime = 1.0f;

Resources::Resources()
    : m_firstPending(NULL), m_lastPending(NULL), m_load(NULL), m_unk3FC(0), m_check(NULL), m_nextSet(0)
{
    m_mutex.Init();
    m_setMutex.Init();
}

void Resources::Init()
{
}

Resources::~Resources()
{
    Resource* next;
    for (Resource* x = m_firstPending; x; x = next)
    {
        next = x->m_next;
        if (x->m_isLoaded)
            x->Unload();
        RemovePending(x);
        Delete(x);
    }
    for (u32 type = 0; type < c_typeCount; ++type)
    {
        ResourceMap& resources = m_resources[type];
        for (ResourceMap::Iterator i = resources.GetBegin(); i != resources.GetEnd(); ++i)
            Check(i->m_second);
        ResourceMap& made = m_made[type];
        for (ResourceMap::Iterator i = made.GetBegin(); i != made.GetEnd(); ++i)
            Check(i->m_second);
    }
    m_setMutex.Shutdown();
    m_mutex.Shutdown();
}

// Reported those that still have users, in other versions of the game
void Resources::Check(Resource* x)
{
    if (!x)
        return;
}

TextureReference Resources::GetReference(u32 type, const ResourceKey& key)
{
    ScopedLock lock(m_mutex);
    u32 id = const_cast<Path&>(key.m_path).GetId();
    ResourceMap& resources = m_resources[type];
    ResourceMap::Iterator i = resources.Find(id);
    Resource* x;
    if (i != resources.GetEnd())
        x = i->m_second;
    else
    {
        x = Create(key, type);
        resources[id] = x;
    }
    if (!x)
        return TextureReference::c_none;
    x->AddUser();
    AddPending(x);
    return TextureReference(static_cast<Texture*>(x));
}

void Resources::AddUser(TextureReference x)
{
    ScopedLock lock(m_mutex);
    x.Get()->AddUser();
}

void Resources::ReleaseReference(TextureReference x)
{
    ScopedLock lock(m_mutex);
    Resource* resource = x.Get();
    resource->RemoveUser();
    if (resource->m_userCount == 0 && !resource->m_next)
        AddPending(resource);
}

void Resources::StartLoading(TextureReference x)
{
    ScopedLock lock(m_mutex);
    Resource* resource = x.Get();
    resource->AddLoadingUser();
    if (u32(resource->m_loadingUserCount) < 2 && !resource->m_next)
        AddPending(resource);
}

void Resources::StopLoading(TextureReference x)
{
    ScopedLock lock(m_mutex);
    Resource* resource = x.Get();
    resource->RemoveLoadingUser();
    if (resource->m_loadingUserCount == 0 && !resource->m_next)
        AddPending(resource);
}

Resource* Resources::Create(const ResourceKey& key, u32 type)
{
    Resource* x;
    switch (type)
    {
    case ResourceType_Texture:
        x = m_factory.CreateTexture(key);
        break;
    case ResourceType_TextureHttp:
        x = m_factory.CreateTextureHttp(key);
        break;
    case ResourceType_Sound:
        x = m_factory.CreateSound(key);
        break;
    case ResourceType_AnimSkeleton:
        x = m_factory.CreateAnimSkeleton(key);
        break;
    case ResourceType_AnimPatchBank:
        x = m_factory.CreateAnimPatchBank(key);
        break;
    case ResourceType_AnimTrack:
        x = m_factory.CreateAnimTrack(key);
        break;
    case ResourceType_AnimMeshVertex:
        x = m_factory.CreateAnimMeshVertex(key);
        break;
    case ResourceType_MusicPart:
        x = m_factory.CreateMusicPart(key);
        break;
    case ResourceType_MusicTrack:
        x = m_factory.CreateMusicTrack(key);
        break;
    case ResourceType_Mesh3D:
        x = m_factory.CreateMesh3D(key);
        break;
    case ResourceType_Skeleton3D:
        x = m_factory.CreateSkeleton3D(key);
        break;
    case ResourceType_Animation3D:
        x = m_factory.CreateAnimation3D(key);
        break;
    case ResourceType_SoundStream:
        x = m_factory.CreateSoundStream(key);
        break;
    case ResourceType_VideoHttp:
        x = m_factory.CreateVideoHttp(key);
        break;
    case ResourceType_PleoDashMpd:
        x = m_factory.CreatePleoDashMpd(key);
        break;
    case ResourceType_MoveGesture:
        x = m_factory.CreateMoveGesture(key);
        break;
    case ResourceType_TextureF780863F:
        x = m_factory.CreateTextureF780863F(key);
        break;
    case ResourceType_TextureHermesCache:
        x = m_factory.CreateTextureHermesCache(key);
        break;
    default:
        return NULL;
    }
    if (x)
        x->Unk2C();
    return x;
}

void Resources::Delete(Resource* x)
{
    if (!x->m_key.m_path.IsDefault())
    {
        if (Find(x->m_key, 0).Get() != TextureReference::c_none.Get())
        {
            ResourceMap& made = m_made[x->GetType()];
            made.erase(made.Find(x->m_key.m_path.GetId()));
        }
        else
        {
            ResourceMap& resources = m_resources[x->GetType()];
            resources.erase(resources.Find(x->m_key.m_path.GetId()));
        }
    }
    delete x;
}

void Resources::AddPending(Resource* x)
{
    if (!x->m_next && !x->m_previous)
    {
        if (m_lastPending)
        {
            if (x != m_lastPending)
            {
                m_lastPending->m_next = x;
                x->m_previous = m_lastPending;
            }
        }
        else
            m_firstPending = x;
        m_lastPending = x;
    }
}

void Resources::RemovePending(Resource* x)
{
    if (x->m_previous)
        x->m_previous->m_next = x->m_next;
    else
        m_firstPending = x->m_next;
    if (x->m_next)
        x->m_next->m_previous = x->m_previous;
    else
        m_lastPending = x->m_previous;
    x->m_previous = NULL;
    x->m_next = NULL;
}

TextureReference Resources::FindReference(const ResourceKey& key, u32 type)
{
    ScopedLock lock(m_mutex);
    ResourceMap& resources = m_resources[type];
    ResourceMap::Iterator i = resources.Find(const_cast<Path&>(key.m_path).GetId());
    if (i != resources.GetEnd())
        return TextureReference(static_cast<Texture*>(i->m_second));
    return TextureReference::c_none;
}

TextureReference Resources::Find(const ResourceKey& key, u32 type)
{
    ScopedLock lock(m_mutex);
    ResourceMap& resources = m_made[type];
    ResourceMap::Iterator i = resources.Find(const_cast<Path&>(key.m_path).GetId());
    if (i != resources.GetEnd())
        return TextureReference(static_cast<Texture*>(i->m_second));
    return TextureReference::c_none;
}

TextureReference Resources::FindReference(const ResourceKey& key)
{
    ScopedLock lock(m_mutex);
    for (s32 type = 0; type < c_typeCount; ++type)
    {
        TextureReference x = FindReference(key, type);
        if (x.IsValid())
            return x;
    }
    return TextureReference::c_none;
}

void Resources::Update()
{
    ScopedLock lock(m_mutex);
    m_loaders.Update();
    UpdatePending();
}

void Resources::UpdatePending()
{
    Resource* x = m_firstPending;
    while (x)
    {
        Resource* next = x->m_next;
        switch (x->m_state)
        {
        case ResourceState_None:
            if (x->m_loadingUserCount && !x->m_isLoaded)
            {
                m_loaders.Load(x);
                x->m_unloadTime = c_unloadTime;
            }
            else if (!x->m_loadingUserCount && x->m_isLoaded)
            {
                x->m_unloadTime -= g_engine.m_unk104;
                if (x->m_unloadTime <= 0.0f)
                    m_loaders.Unload(x);
            }
            else if (x->m_userCount == 0)
            {
                RemovePending(x);
                Delete(x);
            }
            else
                RemovePending(x);
            break;
        case ResourceState_Failed:
            if (!x->m_loadingUserCount)
                m_loaders.Unload(x);
            break;
        }
        x = next;
    }
}

void Resources::AddSet(ResourceSet* set)
{
    ScopedLock lock(m_setMutex);
    set->m_id = m_nextSet++;
    m_sets[set->m_id] = set;
}

void Resources::RemoveSet(ResourceSet* set)
{
    ScopedLock lock(m_setMutex);
    m_sets.erase(m_sets.Find(u32(set->m_id)));
    set->m_id = u32(-1);
}

ResourceSet* Resources::GetSet(u32 id)
{
    ScopedLock lock(m_setMutex);
    Map<u32, ResourceSet*>::Iterator i = m_sets.Find(id);
    if (i != m_sets.GetEnd())
        return i->m_second;
    return NULL;
}

Texture* Resources::Acquire(u32 type, const ResourceKey& key)
{
    ScopedLock lock(m_mutex);
    Resource* x;
    ResourceMap& made = m_made[type];
    ResourceMap::Iterator i = made.Find(const_cast<Path&>(key.m_path).GetId());
    if (i == made.GetEnd())
    {
        x = m_factory.CreateBlankTexture(key);
        x->SetState(ResourceState_None);
        x->m_isLoaded = 1;
        if (!x->m_key.m_path.IsDefault())
            made[x->m_key.m_path.GetId()] = x;
    }
    else
        x = i->m_second;
    x->AddUser();
    x->AddLoadingUser();
    return static_cast<Texture*>(x);
}

void Resources::Release(Texture* texture)
{
    ScopedLock lock(m_mutex);
    Resource* x = texture;
    x->RemoveLoadingUser();
    x->RemoveUser();
    if (x->m_loadingUserCount == 0 && x->m_userCount == 0)
        Delete(x);
}

bbool Resources::IsPrepared(const ResourceKey& key)
{
    if (m_check)
        return m_check(key, 0);
    return 0;
}

bbool Resources::LoadPrepared(const ResourceKey& key, u32& pending, bbool unk)
{
    if (m_load)
        return m_load(key, pending, unk);
    return 0;
}

void Resources::Unk32E9A0()
{
    for (u32 type = 0; type < c_typeCount; ++type)
    {
        ResourceMap& resources = m_resources[type];
        for (ResourceMap::Iterator i = resources.GetBegin(); i != resources.GetEnd(); ++i)
            i->m_second->Unk20();
    }
}

}  // namespace engine
