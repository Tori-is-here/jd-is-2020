#ifndef ENGINE_RESOURCE_TYPES_H
#define ENGINE_RESOURCE_TYPES_H

#include "AnimationFile.h"
#include "ObjectFactory.h"
#include "Resource.h"
#include "Vector.h"

namespace engine {

class Animation3D;
class ModelData;
class PleoDashMpd;
class Skeleton3D;

// Resources whose functions aren't written yet. The names are confirmed by the
// ids of the classes, if there is no comment

// What a 3D model's animation moves
class Skeleton3DResource : public Resource {
public:
    Skeleton3DResource(const Path& path);
    virtual ~Skeleton3DResource();
    virtual u32 GetClassId() const { return 0xE9CA3666; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xE9CA3666)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_Skeleton3D; }
    virtual bbool Load();
    virtual void UnloadData();
    virtual bbool Unk38() const { return 1; }

    bbool Load(u32& platform);

private:
    bbool Load(const Path& path, u32& platform, bbool unk1, bbool unk2);
    void OnLoaded(const Path& path, u32& platform, bbool unk);

    u32 m_unk54;
    Skeleton3D* m_data;
    bbool m_unk5C;
};

class Animation3DResource : public Resource {
public:
    Animation3DResource(const Path& path);
    virtual ~Animation3DResource();
    virtual u32 GetClassId() const { return 0xFEDD68D6; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xFEDD68D6)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_Animation3D; }
    virtual bbool Load();
    virtual void UnloadData();
    virtual bbool Unk38() const { return 1; }

    bbool Load(u32& platform);

private:
    bbool Load(const Path& path, u32& platform, bbool unk1, bbool unk2);
    void OnLoaded(const Path& path, u32& platform, bbool unk);

    u32 m_unk54;
    Animation3D* m_data;
    bbool m_unk5C;
};

class Mesh3DResource : public Resource {
public:
    Mesh3DResource(const Path& path);
    virtual ~Mesh3DResource();
    virtual u32 GetClassId() const { return 0xA6FEEABF; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xA6FEEABF)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_Mesh3D; }
    virtual bbool Load();
    virtual void UnloadData();
    virtual bbool Unk38() const { return 1; }

    bbool Load(u32& platform);

private:
    bbool Load(const Path& path, u32& platform, bbool unk1, bbool unk2);
    void OnLoaded(const Path& path, u32& platform, bbool unk);

    u32 m_unk54;
    ModelData* m_data;
    bbool m_unk5C;
};

class AnimSkeletonResource : public Resource {
public:
    AnimSkeletonResource(const Path& path);
    virtual ~AnimSkeletonResource();
    virtual u32 GetClassId() const { return 0x481DD42F; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0x481DD42F)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_AnimSkeleton; }
    virtual bbool Load();
    virtual void UnloadData();

    bbool Load(const u32& platform);

private:
    AnimationFile* m_data;
    bbool m_unk58;

    friend class Object30C;
};

class AnimPatchBankResource : public Resource {
public:
    AnimPatchBankResource(const Path& path) : Resource(path), m_data(NULL), m_unk58(1) {}
    virtual ~AnimPatchBankResource() {}
    virtual u32 GetClassId() const { return 0x1FD77FE8; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0x1FD77FE8)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_AnimPatchBank; }
    virtual bbool Load();
    virtual void UnloadData();

private:
    AnimationFile* m_data;
    bbool m_unk58;

    friend class Object30C;
};

// The movement of a skeleton. It has no id of its own, so the name is a guess
class AnimTrackResource : public Resource {
public:
    AnimTrackResource(const Path& path);
    virtual ~AnimTrackResource();
    virtual u32 GetType() { return ResourceType_AnimTrack; }
    virtual bbool Load();
    virtual void UnloadData();

private:
    bbool m_unk54;
    AnimationFile* m_data;

    friend class Object30C;
};

class AnimMeshVertexResource : public Resource {
public:
    AnimMeshVertexResource(const Path& path) : Resource(path), m_data(NULL), m_unk58(1) {}
    virtual ~AnimMeshVertexResource() {}
    virtual u32 GetClassId() const { return 0xD3F1C1DF; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xD3F1C1DF)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_AnimMeshVertex; }
    virtual bbool Load();
    virtual void UnloadData();

private:
    AnimationFile* m_data;
    bbool m_unk58;

    friend class Object30C;
};

// The start of a video on the internet
class VideoHttpResource : public Resource {
public:
    VideoHttpResource() : m_isCached(false) {}
    VideoHttpResource(const ResourceKey& key);
    virtual ~VideoHttpResource() {}
    virtual u32 GetClassId() const { return 0x5807D925; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0x5807D925)
            return 1;
        return Resource::IsClass(id);
    }
    virtual void* Create() const { return NewObject<VideoHttpResource>(); }
    virtual u32 GetType() { return ResourceType_VideoHttp; }
    virtual bbool Load();
    virtual void UnloadData() {}

private:
    Path GetCachePath();
    void Save(const Path& path);

    Vector<u8> m_data;
    bool m_isCached;
};

// The list of the parts of a video
class PleoDashMpdResource : public Resource {
public:
    PleoDashMpdResource(const ResourceKey& key);
    virtual ~PleoDashMpdResource();
    virtual u32 GetClassId() const { return 0xBBBD17C3; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xBBBD17C3)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_PleoDashMpd; }
    virtual bbool Load();
    virtual void UnloadData();

private:
    PleoDashMpd* m_data;
};

// A picture on the internet
class TextureHttp : public Resource {
public:
    TextureHttp(const ResourceKey& key);
    virtual ~TextureHttp();
    virtual u32 GetClassId() const { return 0xE6D9697F; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xE6D9697F)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_TextureHttp; }
    virtual bbool Load();
    virtual void UnloadData();

private:
    Texture* m_texture;
};

// A picture that is read by the FileCache. The real name isn't known
class TextureF780863F : public Resource {
public:
    TextureF780863F(const ResourceKey& key);
    virtual ~TextureF780863F();
    virtual u32 GetClassId() const { return 0xF780863F; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0xF780863F)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_TextureF780863F; }
    virtual bbool Load();
    virtual void UnloadData();

private:
    Texture* m_texture;
};

// A picture that the online service has loaded
class TextureHermesCache : public Resource {
public:
    TextureHermesCache(const ResourceKey& key);
    virtual ~TextureHermesCache();
    virtual u32 GetClassId() const { return 0x309485A4; }
    virtual bbool IsClass(u32 id) const
    {
        if (id == 0x309485A4)
            return 1;
        return Resource::IsClass(id);
    }
    virtual u32 GetType() { return ResourceType_TextureHermesCache; }
    virtual bbool Load() { return 1; }
    virtual void UnloadData();

private:
    Texture* m_texture;
    ResourceKey m_source;
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_TYPES_H
