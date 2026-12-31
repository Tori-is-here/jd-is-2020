#ifndef ENGINE_RESOURCE_H
#define ENGINE_RESOURCE_H

#include "Path.h"
#include "ResourceKey.h"

namespace engine {

enum ResourceState {
    ResourceState_None,
    ResourceState_Busy,       // a function of the game loads it
    ResourceState_Loading,
    ResourceState_Unloading,
    ResourceState_Failed
};

class ResourceInterface {
public:
    virtual ~ResourceInterface() {}
    virtual bbool IsClass(u32 id) const = 0;
    virtual u32 GetClassId() const = 0;
};

// Something that is loaded from a file, such as a texture or a sound. The
// names in this file are guesses
class Resource : public ResourceInterface {
public:
    Resource();
    Resource(const ResourceKey& key);
    Resource(const Path& path);
    virtual ~Resource();
    virtual u32 GetClassId() const { return 0x3205E118; }
    virtual bbool IsClass(u32 id) const { return id == 0x3205E118; }
    virtual void Unk14() {}
    virtual void* Create() const { return NULL; }
    virtual u32 GetType() = 0;
    virtual void Unk20() {}
    virtual bbool Load() = 0;
    virtual void UnloadData() = 0;
    virtual void Unk2C() {}
    virtual bbool Unk30() { return 0; }
    // Whether there is no file to load it from
    virtual bbool HasNoFile() const;

    void AddUser();
    void RemoveUser();
    // That need it to be loaded soon
    void AddLoadingUser();
    void RemoveLoadingUser();
    void Unload();
    void ResetState();
    void SetState(s32 x);

    const ResourceKey& GetKey() const { return m_key; }
    const Path& GetPath() const { return m_key.m_path; }
    // Where it is read from
    const Path& GetFilePath() const { return m_key.m_isFile ? m_file : m_key.m_path; }
    bbool IsLoaded() const { return m_isLoaded; }
    s32 GetState() const { return m_state; }
    bbool HasLoadingUsers() const { return m_loadingUserCount; }
    u32 GetLoadingUserCount() const { return m_loadingUserCount; }

protected:
    ResourceKey m_key;
    Path m_file;
    s32 m_state;
    s32 m_userCount;
    s32 m_loadingUserCount;
    f32 m_unloadTime;  // when it has no users
    bbool m_isLoaded;
    // In the list of those whose users have changed
    Resource* m_previous;
    Resource* m_next;

    friend class ResourceLoader;
    friend class Resources;
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_H
