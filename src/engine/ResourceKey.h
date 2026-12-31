#ifndef ENGINE_RESOURCE_KEY_H
#define ENGINE_RESOURCE_KEY_H

#include "Path.h"
#include "TextureReference.h"

namespace engine {

// Where a resource is. The class's name is a guess
struct ResourceKey {
    ResourceKey() : m_isFile(1) {}
    ResourceKey(const Path& path) : m_path(path) { m_isFile = IsFile(m_path); }
    ResourceKey(const String8& url) : m_path(url, Path::Flag_KeepSlashes | Path::Flag_KeepCase) { m_isFile = IsFile(m_path); }

    static bbool IsFile(const Path& path)
    {
        static char s_https[] = "https://";
        static char s_http[] = "http://";
        String8 text;
        path.ToString(text);
        return !text.StartsWith(s_https) && !text.StartsWith(s_http);
    }

    Path m_path;
    bbool m_isFile;  // and not on the internet
};

enum ResourceType {
    ResourceType_Texture,
    ResourceType_Sound,
    ResourceType_AnimTrack,
    ResourceType_AnimSkeleton,
    ResourceType_AnimPatchBank,
    ResourceType_MusicPart,
    ResourceType_MusicTrack,
    ResourceType_Mesh3D,
    ResourceType_Skeleton3D,
    ResourceType_Animation3D,
    ResourceType_AnimMeshVertex,
    ResourceType_SoundStream,
    ResourceType_VideoHttp,
    ResourceType_MoveGesture,
    ResourceType_TextureHttp,
    ResourceType_PleoDashMpd,
    ResourceType_TextureF780863F,
    ResourceType_TextureHermesCache
};

// All types of resources have the same kind of reference
TextureReference LoadResource(void* user, u32 type, const ResourceKey& key);
void ReleaseResource(void* user, TextureReference x);

}  // namespace engine

#endif  // ENGINE_RESOURCE_KEY_H
