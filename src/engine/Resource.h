#ifndef ENGINE_RESOURCE_H
#define ENGINE_RESOURCE_H

#include "Path.h"
#include "ResourceKey.h"

namespace engine {

// Something that is loaded from a file, such as a texture or a sound. The
// names in this file are guesses
class Resource {
public:
    Resource();
    Resource(const ResourceKey& key);
    Resource(const Path& path);
    virtual ~Resource();
    virtual bbool IsClass(u32 id) const { return id == 0x3205E118; }
    virtual u32 GetClassId() const { return 0x3205E118; }
    virtual void Unk14() {}
    virtual bbool Unk18() { return 0; }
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
    void ClearUnk38();
    void SetUnk38(s32 x);

    const Path& GetPath() const { return m_key.m_path; }
    // Where it is read from
    const Path& GetFilePath() const { return m_key.m_isFile ? m_file : m_key.m_path; }
    bbool IsLoaded() const { return m_isLoaded; }
    s32 GetUnk38() const { return m_unk38; }

protected:
    ResourceKey m_key;
    Path m_file;
    s32 m_unk38;
    s32 m_userCount;
    s32 m_loadingUserCount;
    f32 m_unk44;
    bbool m_isLoaded;
    s32 m_unk4C;
    s32 m_unk50;
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_H
