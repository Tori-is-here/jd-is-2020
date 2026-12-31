#ifndef ENGINE_FILE_CACHE_H
#define ENGINE_FILE_CACHE_H

#include "BlockStream.h"
#include "File.h"
#include "Map.h"
#include "Singleton.h"
#include "Thread.h"

#include <list>

namespace engine {

// A file in a cache that is open. It has one position for reading and another
// one for writing
class CacheFile {
public:
    virtual ~CacheFile() {}
    virtual bbool Has(u32 size) = 0;  // whether there is as much left to read
    virtual u64 SeekRead(u64 offset, SeekOrigin origin) = 0;
    virtual bbool Read(void* data, u32 size, u32* done) = 0;
    virtual u64 SeekWrite(u64 offset, SeekOrigin origin) = 0;
    virtual bbool Write(const void* data, u32 size, u32* done) = 0;
    virtual u64 GetSize() = 0;
    virtual u64 GetTime() = 0;
    virtual const Path& GetPath() = 0;
};

class StoredCacheFile : public CacheFile {
public:
    StoredCacheFile() : m_file(new (MemoryId_File) File), m_readPosition(0), m_writePosition(0) { m_mutex.Init(); }
    virtual ~StoredCacheFile();
    virtual bbool Has(u32 size);
    virtual u64 SeekRead(u64 offset, SeekOrigin origin);
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual u64 SeekWrite(u64 offset, SeekOrigin origin);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual u64 GetSize();
    virtual u64 GetTime();
    virtual const Path& GetPath();

    bbool Open(const Path& path, u32 mode);
    void Close();

private:
    void Move(u64 offset, SeekOrigin origin, u64& position);

    Mutex m_mutex;
    File* m_file;
    u64 m_readPosition;
    u64 m_writePosition;
    Path m_path;
};

class MemoryCacheFile : public CacheFile {
public:
    MemoryCacheFile(u64 capacity)
        : m_stream(new (MemoryId_File) BlockStream(capacity)), m_readPosition(0), m_writePosition(0)
    {
        m_mutex.Init();
    }
    MemoryCacheFile(const MemoryCacheFile& x)
        : m_stream(new (MemoryId_File) BlockStream(*x.m_stream)), m_readPosition(0), m_writePosition(0), m_path(x.m_path)
    {
        m_mutex.Init();
    }
    virtual ~MemoryCacheFile();
    virtual bbool Has(u32 size);
    virtual u64 SeekRead(u64 offset, SeekOrigin origin);
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual u64 SeekWrite(u64 offset, SeekOrigin origin);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual u64 GetSize();
    virtual u64 GetTime();
    virtual const Path& GetPath();

    bbool Open(const Path& path, u32 mode);
    void Close();

private:
    void Move(u64 offset, SeekOrigin origin, u64& position);

    Mutex m_mutex;
    BlockStream* m_stream;
    u64 m_readPosition;
    u64 m_writePosition;
    Path m_path;
};

// What a cache knows of one of its files, and who has it open
struct CachedFile {
    typedef std::list<CacheFile*, StdAllocator> Readers;

    CachedFile(MemoryCacheFile* memory)
        : m_memory(memory), m_stored(NULL), m_time(0), m_size(0), m_writing(false), m_isStored(false)
    {
    }
    CachedFile(StoredCacheFile* stored)
        : m_memory(NULL), m_stored(stored), m_time(0), m_size(0), m_writing(false), m_isStored(true)
    {
    }
    ~CachedFile()
    {
        for (Readers::iterator i = m_readers.begin(), end = m_readers.end(); i != end; ++i)
        {
            delete *i;
            *i = NULL;
        }
        delete m_memory;
        m_memory = NULL;
        delete m_stored;
        m_stored = NULL;
    }

    MemoryCacheFile* m_memory;
    StoredCacheFile* m_stored;
    Readers m_readers;
    u64 m_time;
    u64 m_size;
    bool m_writing;
    bool m_isStored;
};

// Keeps the files that the game downloads and records. Each kind of them has a
// cache of its own, in the storage or, without one, in the memory
class FileCache : public Singleton<FileCache> {
public:
    enum Id {
        Id_Online,
        Id_Upload,
        Id_VideoCapture,
        Id_UserContent,
        Id_Autodance,
        Id_Download,
        Id_DownloadedMaps,
        Id_Count
    };

    FileCache();
    virtual ~FileCache();

    void Init();
    void Shutdown();
    void Start();
    const Path& GetPath(s32 id) const;
    void GetFiles(s32 id, Vector<FileEntry>& files);
    void GetFiles(s32 id, const Path& directory, Vector<FileEntry>& files);
    bbool IsInMemory(s32 id) const;
    bbool IsReady(s32 id) const;
    void Clear(s32 id);
    CacheFile* OpenToWrite(const Path& path, u32 mode, u64 size);
    CacheFile* OpenToRead(const Path& path);
    void Close(CacheFile* file);
    bbool Delete(const Path& path);
    bbool MakeDirectory(const Path& path);
    bbool RemoveDirectory(const Path& path);
    bbool Contains(const Path& path);

private:
    typedef Map<String8, CachedFile*> Files;

    struct Cache {
        Cache() : m_maxSize(0), m_size(0), m_inMemory(false), m_canEvict(false), m_ready(false) { m_mutex.Init(); }
        ~Cache() { m_mutex.Shutdown(); }

        Mutex m_mutex;
        Path m_path;
        Files m_files;
        u64 m_maxSize;
        u64 m_size;
        bool m_inMemory;
        bool m_canEvict;  // deletes the oldest files if there isn't enough room
        bool m_ready;
    };

    struct Settings {
        Settings(const char* name, u64 memorySize, u64 storageSize, bool canEvict, bool temporary, bool other)
            : m_name(name), m_memorySize(memorySize), m_storageSize(storageSize), m_canEvict(canEvict),
              m_temporary(temporary), m_other(other)
        {
        }

        String8 m_name;
        u64 m_memorySize;
        u64 m_storageSize;
        bool m_canEvict;
        bool m_temporary;  // the files are deleted when the game starts
        bool m_other;      // for the other storage, if there is one
    };

    static Settings s_settings[Id_Count];

    void InitCache(s32 id);
    void Scan(s32 id);
    void Update(Cache& cache, CachedFile* file, const Path& path, u64 size, u64 time, bbool deleted);
    CacheFile* OpenToWrite(s32 id, const Path& path, u32 mode, u64 size, CachedFile** found);
    CacheFile* OpenToRead(s32 id, const Path& path, CachedFile** found);
    s32 Find(const Path& path) const;
    Path FindOldest(s32 id);
    bbool MakeRoom(s32 id, u64 size);

    static u32 ScanAll(void* cache);

    Cache m_caches[Id_Count];
    Thread* m_thread;
    volatile bool m_stop;
    Event m_start;
};

}  // namespace engine

#endif  // ENGINE_FILE_CACHE_H
