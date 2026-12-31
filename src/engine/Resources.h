#ifndef ENGINE_RESOURCES_H
#define ENGINE_RESOURCES_H

#include "Map.h"
#include "ResourceFactory.h"
#include "ResourceKey.h"
#include "ResourceLoaders.h"
#include "Singleton.h"
#include "Thread.h"

namespace engine {

class Resource;
struct ResourceSet;

// All textures, sounds and other things that are loaded from files. Each one
// is kept as long as it has users. The names are guesses
class Resources : public Singleton<Resources> {
public:
    typedef Map<u32, Resource*> ResourceMap;  // by the ids of their paths
    // Can load a resource without its file
    typedef bbool (*LoadFunction)(const ResourceKey& key, u32& pending, bbool unk);
    typedef bbool (*CheckFunction)(const ResourceKey& key, bbool unk);

    Resources();
    virtual ~Resources();

    // Adds it if it is new. It isn't loaded before StartLoading is called
    TextureReference GetReference(u32 type, const ResourceKey& key);
    void AddUser(TextureReference x);
    void ReleaseReference(TextureReference x);
    void StartLoading(TextureReference x);
    void StopLoading(TextureReference x);
    // Nothing if it isn't there
    TextureReference FindReference(const ResourceKey& key, u32 type);
    // The same, for those that Acquire has made
    TextureReference Find(const ResourceKey& key, u32 type);
    // Of any type
    TextureReference FindReference(const ResourceKey& key);
    void Init();
    void InitLoaders() { m_loaders.Init(); }
    void ShutdownLoaders(bbool now) { m_loaders.Shutdown(now); }
    void Update();

    // The sets of resources that objects use have numbers
    void AddSet(ResourceSet* set);
    void RemoveSet(ResourceSet* set);
    ResourceSet* GetSet(u32 id);

    // Makes a texture that isn't loaded from a file, or adds a user to it
    Texture* Acquire(u32 type, const ResourceKey& key);
    void Release(Texture* texture);

    bbool IsPrepared(const ResourceKey& key);
    bbool LoadPrepared(const ResourceKey& key, u32& pending, bbool unk);
    void Unk32E9A0();

private:
    void Check(Resource* x);
    Resource* Create(const ResourceKey& key, u32 type);
    void Delete(Resource* x) NEVER_INLINE;
    void AddPending(Resource* x);
    void RemovePending(Resource* x);
    void UpdatePending();

    static const u32 c_typeCount = 18;

    u32 m_unk4;
    ResourceMap m_resources[c_typeCount];
    TextureReference m_unk1B8[c_typeCount];
    ResourceMap m_made[c_typeCount];  // by Acquire
    Resource* m_firstPending;         // whose users have changed
    Resource* m_lastPending;
    ResourceFactory m_factory;
    ResourceLoaders m_loaders;
    Mutex m_mutex;
    Mutex m_setMutex;
    LoadFunction m_load;
    u32 m_unk3FC;
    CheckFunction m_check;
    Map<u32, ResourceSet*> m_sets;
    u32 m_nextSet;
};

}  // namespace engine

#endif  // ENGINE_RESOURCES_H
