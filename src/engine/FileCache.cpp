#include "FileCache.h"

#include "SystemAdapter.h"
#include "ThreadFactory.h"

#include <algorithm>

namespace engine {

FileCache::Settings FileCache::s_settings[Id_Count] = {
    Settings("online", 0x400000, 0x3200000, true, false, false),
    Settings("upload", 0x6400000, 0x1F400000, true, false, false),
    Settings("vidcap", 1, 0, false, true, false),
    Settings("ugcsave", 0x3200000, 0x3200000, false, true, false),
    Settings("autodance", 0x3200000, 0x3200000, false, true, false),
    Settings("download", 0, 0xF00000, true, false, false),
    Settings("dwldmaps", 0, 0x400000, false, false, true),
};

FileCache::FileCache() : m_thread(NULL), m_stop(false) { m_start.Init(0, 1); }

FileCache::~FileCache()
{
    if (m_thread)
    {
        m_stop = true;
        m_start.Set();
        m_thread->Join(NULL);
        m_thread->Terminate();
        Singleton<ThreadFactory>::s_instance->Destroy(m_thread);
    }
    m_start.Shutdown();
}

void FileCache::Init()
{
    for (s32 i = 0; i < Id_Count; ++i)
        InitCache(i);
    m_thread = Singleton<ThreadFactory>::s_instance->Create(ScanAll, this, &g_threadInfo[53]);
}

void FileCache::Shutdown() { m_stop = true; }

void FileCache::Start() { m_start.Set(); }

const Path& FileCache::GetPath(s32 id) const { return m_caches[id].m_path; }

void FileCache::GetFiles(s32 id, Vector<FileEntry>& files)
{
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    Files& map = cache.m_files;
    Files::Iterator end = map.GetEnd();
    for (Files::Iterator i = map.GetBegin(); i != end; ++i)
    {
        CachedFile* file = i->m_second;
        FileEntry entry;
        entry.m_path = Path(i->m_first, cache.m_path.GetFlags());
        entry.m_size = file->m_size;
        entry.m_time = file->m_time;
        files.push_back(entry);
    }
}

void FileCache::GetFiles(s32 id, const Path& directory, Vector<FileEntry>& files)
{
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    FileEntry entry;
    Files::Iterator end = cache.m_files.GetEnd();
    for (Files::Iterator i = cache.m_files.GetBegin(); i != end; ++i)
    {
        entry.m_path = Path(i->m_first, cache.m_path.GetFlags());
        if (entry.m_path.StartsWith(directory))
        {
            CachedFile* file = i->m_second;
            entry.m_size = file->m_size;
            entry.m_time = file->m_time;
            files.push_back(entry);
        }
    }
}

bbool FileCache::IsInMemory(s32 id) const { return m_caches[id].m_inMemory; }

bbool FileCache::IsReady(s32 id) const { return m_caches[id].m_ready; }

void FileCache::Clear(s32 id)
{
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    Files files = cache.m_files;
    Files::Iterator end = files.GetEnd();
    for (Files::Iterator i = files.GetBegin(); i != end && !m_stop; ++i)
        Delete(Path(i->m_first, cache.m_path.GetFlags()));
}

CacheFile* FileCache::OpenToWrite(const Path& path, u32 mode, u64 size)
{
    s32 id = Find(path);
    if (id == Id_Count)
        return NULL;
    if (!Contains(path) && !MakeRoom(id, size))
        return NULL;
    return OpenToWrite(id, path, mode | FileMode_Create | FileMode_Write, size, NULL);
}

CacheFile* FileCache::OpenToRead(const Path& path)
{
    s32 id = Find(path);
    if (id == Id_Count)
        return NULL;
    if (Contains(path))
        return OpenToRead(id, path, NULL);
    return NULL;
}

void FileCache::Close(CacheFile* file)
{
    const Path& path = file->GetPath();
    s32 id = Find(path);
    if (id == Id_Count)
        return;
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    Files::Iterator end = cache.m_files.GetEnd();
    for (Files::Iterator i = cache.m_files.GetBegin(); i != end; ++i)
    {
        CachedFile* entry = i->m_second;
        if (file == entry->m_memory)
        {
            Update(cache, entry, path, file->GetSize(), file->GetTime(), 0);
            entry->m_memory->Close();
            entry->m_writing = false;
            return;
        }
        if (file == entry->m_stored)
        {
            Update(cache, entry, path, file->GetSize(), file->GetTime(), 0);
            entry->m_stored->Close();
            entry->m_writing = false;
            return;
        }
        CachedFile::Readers::iterator reader = std::find(entry->m_readers.begin(), entry->m_readers.end(), file);
        if (reader != entry->m_readers.end())
        {
            entry->m_readers.erase(reader);
            delete file;
            return;
        }
    }
}

bbool FileCache::Delete(const Path& path)
{
    s32 id = Find(path);
    if (id == Id_Count)
        return 0;
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    Files::Iterator i = cache.m_files.Find(path.ToString());
    if (i != cache.m_files.GetEnd())
    {
        CachedFile* file = i->m_second;
        if (!file->m_writing && file->m_readers.empty())
        {
            if (file->m_isStored && !DeleteFile(path))
                return 0;
            Update(cache, file, path, 0, 0, 1);
            delete i->m_second;
            i->m_second = NULL;
            cache.m_files.erase(i);
            return 1;
        }
    }
    return 0;
}

bbool FileCache::MakeDirectory(const Path& path)
{
    s32 id = Find(path);
    if (id == Id_Count)
        return 0;
    if (m_caches[id].m_inMemory)
        return 1;
    return engine::MakeDirectory(path) == 1;
}

bbool FileCache::RemoveDirectory(const Path& path)
{
    s32 id = Find(path);
    if (id == Id_Count)
        return 0;
    if (m_caches[id].m_inMemory)
        return 1;
    return engine::RemoveDirectory(path) == 1;
}

bbool FileCache::Contains(const Path& path)
{
    s32 id = Find(path);
    if (id != Id_Count)
    {
        Cache& cache = m_caches[id];
        ScopedLock lock(cache.m_mutex);
        Files::Iterator i = cache.m_files.Find(path.ToString());
        return i != cache.m_files.GetEnd();
    }
    return 0;
}

void FileCache::InitCache(s32 id)
{
    const Settings& settings = s_settings[id];
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    bbool hasStorage = GetSystem()->HasStorage();
    bbool hasOther = GetSystem()->HasOtherStorage();
    if (settings.m_storageSize != 0 && settings.m_other && hasOther)
    {
        cache.m_path = GetSystem()->GetOtherStorage();
        cache.m_inMemory = false;
    }
    else if (settings.m_storageSize != 0 && hasStorage)
    {
        cache.m_path = GetSystem()->GetStorage();
        cache.m_inMemory = false;
    }
    else
    {
        cache.m_path = Path("ram:\\", Path::Flag_Writable);
        cache.m_inMemory = true;
    }
    cache.m_path += settings.m_name;
    cache.m_path.AddSlash();
    cache.m_size = 0;
    cache.m_maxSize = cache.m_inMemory ? settings.m_memorySize : settings.m_storageSize;
    cache.m_canEvict = settings.m_canEvict;
}

// Finds the files that are there from the last time
void FileCache::Scan(s32 id)
{
    Cache& cache = m_caches[id];
    InitCache(id);
    ScopedLock lock(cache.m_mutex);
    if (!cache.m_inMemory && MakeDirectory(cache.m_path))
    {
        Vector<FileEntry> files;
        ListFiles(cache.m_path, files, 1);
        const Settings& settings = s_settings[id];
        for (FileEntry* i = files.begin(), *end = files.end(); i != end; ++i)
        {
            if (GetSystem()->Unk2C())
                break;
            if (settings.m_temporary)
                DeleteFile(i->m_path);
            else
            {
                StoredCacheFile* stored = new (MemoryId_Stream) StoredCacheFile;
                CachedFile* file = new (MemoryId_Stream) CachedFile(stored);
                file->m_size = i->m_size;
                file->m_time = i->m_time;
                cache.m_size += file->m_size;
                cache.m_files[i->m_path.ToString()] = file;
            }
        }
    }
    cache.m_ready = true;
}

void FileCache::Update(Cache& cache, CachedFile* file, const Path& path, u64 size, u64 time, bbool deleted)
{
    cache.m_size += size - file->m_size;
    file->m_size = size;
    file->m_time = time;
}

CacheFile* FileCache::OpenToWrite(s32 id, const Path& path, u32 mode, u64 size, CachedFile** found)
{
    if (found)
        *found = NULL;
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    CacheFile* result;
    CachedFile* file;
    Files::Iterator i = cache.m_files.Find(path.ToString());
    if (i == cache.m_files.GetEnd())
    {
        if (cache.m_inMemory)
        {
            MemoryCacheFile* made = new (MemoryId_Stream) MemoryCacheFile(size);
            if (!made->Open(path, mode))
            {
                delete made;
                return NULL;
            }
            file = new (MemoryId_Stream) CachedFile(made);
            file->m_writing = true;
            Update(cache, file, path, size, made->GetTime(), 0);
            result = made;
        }
        else
        {
            StoredCacheFile* made = new (MemoryId_Stream) StoredCacheFile;
            if (!made->Open(path, mode))
            {
                delete made;
                return NULL;
            }
            file = new (MemoryId_Stream) CachedFile(made);
            file->m_writing = true;
            Update(cache, file, path, size, made->GetTime(), 0);
            result = made;
        }
        cache.m_files[path.ToString()] = file;
    }
    else
    {
        file = i->m_second;
        if (file->m_writing || !file->m_readers.empty())
            return NULL;
        if (!file->m_isStored)
        {
            delete file->m_memory;
            file->m_memory = NULL;
            file->m_memory = new (MemoryId_Stream) MemoryCacheFile(size);
            if (!file->m_memory->Open(path, mode))
                return NULL;
            Update(cache, file, path, file->m_memory->GetSize(), file->m_memory->GetTime(), 0);
            result = file->m_memory;
        }
        else
        {
            if (!file->m_stored->Open(path, mode))
                return NULL;
            Update(cache, file, path, file->m_stored->GetSize(), file->m_stored->GetTime(), 0);
            result = file->m_stored;
        }
        file->m_writing = true;
    }
    if (found)
        *found = file;
    return result;
}

CacheFile* FileCache::OpenToRead(s32 id, const Path& path, CachedFile** found)
{
    if (found)
        *found = NULL;
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    Files::Iterator i = cache.m_files.Find(path.ToString());
    if (i == cache.m_files.GetEnd())
        return NULL;
    CachedFile* file = i->m_second;
    CacheFile* reader = NULL;
    if (file->m_writing)
        return NULL;
    if (!file->m_isStored)
    {
        MemoryCacheFile* made = new (MemoryId_Stream) MemoryCacheFile(*file->m_memory);
        if (!made->Open(path, FileMode_Read))
        {
            delete made;
            return NULL;
        }
        Update(cache, file, path, made->GetSize(), made->GetTime(), 0);
        reader = made;
    }
    else
    {
        StoredCacheFile* made = new (MemoryId_Stream) StoredCacheFile;
        if (!made->Open(path, FileMode_Read))
        {
            delete made;
            return NULL;
        }
        Update(cache, file, path, made->GetSize(), made->GetTime(), 0);
        reader = made;
    }
    file->m_readers.push_back(reader);
    if (found)
        *found = file;
    return reader;
}

// The cache that the path is in, or Id_Count
s32 FileCache::Find(const Path& path) const
{
    if (path.IsWritable())
    {
        for (s32 i = 0; i < Id_Count; ++i)
        {
            if (path.StartsWith(m_caches[i].m_path))
                return i;
        }
    }
    return Id_Count;
}

// Of the files that nobody is using
Path FileCache::FindOldest(s32 id)
{
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    Path oldest;
    u64 time = ~0ull;
    Files::Iterator end = cache.m_files.GetEnd();
    for (Files::Iterator i = cache.m_files.GetBegin(); i != end; ++i)
    {
        CachedFile* file = i->m_second;
        if (file->m_time < time && !file->m_writing && file->m_readers.empty())
        {
            oldest = Path(i->m_first, cache.m_path.GetFlags());
            time = file->m_time;
        }
    }
    return oldest;
}

bbool FileCache::MakeRoom(s32 id, u64 size)
{
    Cache& cache = m_caches[id];
    ScopedLock lock(cache.m_mutex);
    if (cache.m_canEvict && cache.m_size + size > cache.m_maxSize)
    {
        while (cache.m_size + size > cache.m_maxSize)
        {
            Path oldest = FindOldest(id);
            if (oldest.IsDefault() || !Delete(oldest))
                return 0;
        }
    }
    return cache.m_size + size <= cache.m_maxSize;
}

u32 FileCache::ScanAll(void* cache)
{
    FileCache* self = static_cast<FileCache*>(cache);
    self->m_start.Wait();
    for (s32 i = 0; i < Id_Count && !self->m_stop; ++i)
        self->Scan(i);
    return 0;
}

MemoryCacheFile::~MemoryCacheFile()
{
    m_mutex.Shutdown();
    delete m_stream;
    m_stream = NULL;
}

bbool MemoryCacheFile::Open(const Path& path, u32 mode)
{
    if (m_stream->Open(path, mode))
    {
        m_readPosition = 0;
        m_writePosition = 0;
        m_path = path;
        return 1;
    }
    m_path.Reset();
    return 0;
}

void MemoryCacheFile::Close()
{
    m_stream->Close();
    m_path.Reset();
}

bbool MemoryCacheFile::Has(u32 size) { return m_readPosition + size <= m_stream->GetSize(); }

u64 MemoryCacheFile::SeekRead(u64 offset, SeekOrigin origin)
{
    ScopedLock lock(m_mutex);
    Move(offset, origin, m_readPosition);
    m_readPosition = m_stream->Seek(m_readPosition, SeekOrigin_Begin);
    return m_readPosition;
}

bbool MemoryCacheFile::Read(void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = m_readPosition == m_stream->Seek(m_readPosition, SeekOrigin_Begin);
    if (result)
    {
        u32 count = 0;
        result = m_stream->Read(data, size, &count);
        m_readPosition += count;
        if (done)
            *done = count;
    }
    return result;
}

u64 MemoryCacheFile::SeekWrite(u64 offset, SeekOrigin origin)
{
    ScopedLock lock(m_mutex);
    Move(offset, origin, m_writePosition);
    m_writePosition = m_stream->Seek(m_writePosition, SeekOrigin_Begin);
    return m_writePosition;
}

bbool MemoryCacheFile::Write(const void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = m_writePosition == m_stream->Seek(m_writePosition, SeekOrigin_Begin);
    if (result)
    {
        u32 count = 0;
        result = m_stream->Write(data, size, &count);
        m_writePosition += count;
        if (done)
            *done = count;
    }
    return result;
}

u64 MemoryCacheFile::GetSize() { return m_stream->GetSize(); }

u64 MemoryCacheFile::GetTime() { return m_stream->GetTime(); }

const Path& MemoryCacheFile::GetPath() { return m_path; }

void MemoryCacheFile::Move(u64 offset, SeekOrigin origin, u64& position)
{
    u64 moved = 0;
    switch (origin)
    {
    case SeekOrigin_Begin:
        moved = offset;
        break;
    case SeekOrigin_Current:
        moved = position + offset;
        break;
    case SeekOrigin_End:
        moved = m_stream->GetSize() + offset;
        break;
    }
    position = moved;
}

StoredCacheFile::~StoredCacheFile()
{
    m_mutex.Shutdown();
    delete m_file;
    m_file = NULL;
}

bbool StoredCacheFile::Open(const Path& path, u32 mode)
{
    if (m_file->Open(path, mode, 0))
    {
        m_readPosition = 0;
        m_writePosition = 0;
        m_path = path;
        return 1;
    }
    m_path.Reset();
    return 0;
}

void StoredCacheFile::Close()
{
    m_file->Close();
    m_path.Reset();
}

bbool StoredCacheFile::Has(u32 size) { return m_readPosition + size <= m_file->GetSize(); }

u64 StoredCacheFile::SeekRead(u64 offset, SeekOrigin origin)
{
    ScopedLock lock(m_mutex);
    Move(offset, origin, m_readPosition);
    m_readPosition = m_file->Seek(m_readPosition, SeekOrigin_Begin);
    return m_readPosition;
}

bbool StoredCacheFile::Read(void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = m_readPosition == m_file->Seek(m_readPosition, SeekOrigin_Begin);
    if (result)
    {
        u32 count = 0;
        result = m_file->Read(data, size, &count);
        m_readPosition += count;
        if (done)
            *done = count;
    }
    return result;
}

u64 StoredCacheFile::SeekWrite(u64 offset, SeekOrigin origin)
{
    ScopedLock lock(m_mutex);
    Move(offset, origin, m_writePosition);
    m_writePosition = m_file->Seek(m_writePosition, SeekOrigin_Begin);
    return m_writePosition;
}

bbool StoredCacheFile::Write(const void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = m_writePosition == m_file->Seek(m_writePosition, SeekOrigin_Begin);
    if (result)
    {
        u32 count = 0;
        result = m_file->Write(data, size, &count);
        m_writePosition += count;
        if (done)
            *done = count;
    }
    return result;
}

u64 StoredCacheFile::GetSize() { return m_file->GetSize(); }

u64 StoredCacheFile::GetTime() { return m_file->GetTime(); }

const Path& StoredCacheFile::GetPath() { return m_path; }

void StoredCacheFile::Move(u64 offset, SeekOrigin origin, u64& position)
{
    u64 moved = 0;
    switch (origin)
    {
    case SeekOrigin_Begin:
        moved = offset;
        break;
    case SeekOrigin_Current:
        moved = position + offset;
        break;
    case SeekOrigin_End:
        moved = m_file->GetSize() + offset;
        break;
    }
    position = moved;
}

}  // namespace engine
