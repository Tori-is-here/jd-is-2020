#include "ResourceTypes.h"

#include "Engine.h"
#include "File.h"
#include "FileCache.h"

#include <cstdio>

namespace engine {

VideoHttpResource::VideoHttpResource(const ResourceKey& key) : Resource(key), m_isCached(false) {}

bbool VideoHttpResource::Load()
{
    if (IsLoaded())
        return 1;
    bbool result = 0;
    Path path = GetCachePath();
    u32 cachedSize = 0;
    if (!GetFileCache()->IsInMemory(FileCache::Id_Download))
    {
        CacheFile* file = GetFileCache()->OpenToRead(path);
        if (file)
        {
            m_data.resize(file->GetSize());
            result = file->Read(&m_data[0], m_data.size(), &cachedSize);
            GetFileCache()->Close(file);
        }
    }
    if (!cachedSize)
    {
        bbool stop = 0;
        FileError error;
        OnlineFile* file = GetFileServer()->OpenOnline(GetUrl(GetPath()), FileMode_Read, &stop, &error);
        if (file)
        {
            if (file->GetSize())
            {
                while (file->IsBusy())
                    Sleep(10);
                if (!file->HasFailed())
                {
                    m_data.resize(file->GetSize());
                    u32 done = result = 0;
                    if (file->Read(&m_data[0], m_data.size(), &done))
                    {
                        if (done == m_data.size())
                            result = 1;
                    }
                    if (m_isCached && !GetFileCache()->IsInMemory(FileCache::Id_Download))
                        Save(path);
                }
            }
            GetFileServer()->Close(file);
        }
    }
    return result;
}

Path VideoHttpResource::GetCachePath()
{
    char name[40];
    sprintf(name, "%u.webm", m_key.m_path.GetId());
    Path path(GetFileCache()->GetPath(FileCache::Id_Download));
    path.AddSlash();
    path = path.WithName(String8(name));
    return path;
}

void VideoHttpResource::Save(const Path& path)
{
    if (GetFileCache()->MakeDirectory(path.GetDirectory()))
    {
        CacheFile* file = GetFileCache()->OpenToWrite(path, 0, m_data.size());
        if (file)
        {
            u32 done = 0;
            file->Write(&m_data[0], m_data.size(), &done);
            GetFileCache()->Close(file);
        }
    }
}

}  // namespace engine
