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
    ResourceType_Sound = 1,
    ResourceType_MusicPart = 5,
    ResourceType_MusicTrack = 6,
    ResourceType_AnimMeshVertex = 10,
    ResourceType_SoundStream = 11,
    ResourceType_VideoData = 12,
    ResourceType_File = 13,
    ResourceType_Video = 15
};

// All types of resources have the same kind of reference
TextureReference LoadResource(void* user, u32 type, const ResourceKey& key);
void ReleaseResource(void* user, TextureReference x);

}  // namespace engine

#endif  // ENGINE_RESOURCE_KEY_H
