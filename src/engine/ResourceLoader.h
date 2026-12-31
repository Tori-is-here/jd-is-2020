#ifndef ENGINE_RESOURCE_LOADER_H
#define ENGINE_RESOURCE_LOADER_H

#include "Resource.h"
#include "SmallVector.h"
#include "Thread.h"
#include "Vector.h"

namespace engine {

// What a loader is made with
struct ResourceLoaderSettings {
    typedef bbool (*Function)(const Resource* x);

    u32 m_thread;        // the index in g_threadInfo
    bbool m_isSorted;    // the resources are loaded in the order of their places on the disc
    bbool m_isDisc;
    Function m_accepts;  // whether it can load the resource
};

// A thread that loads resources, and unloads them. The strings of the game
// call it ResourceLoader and ResourceLoadWorker
class ResourceLoader {
public:
    ResourceLoader(const ResourceLoaderSettings& settings);
    ~ResourceLoader();

    void Start();
    void Stop(bbool now);
    // Tells the resources that are done
    void Update();
    void Load(Resource* x);
    void Unload(Resource* x);
    bbool Accepts(const Resource* x) const { return m_settings.m_accepts(x); }

private:
    struct Entry {
        Entry() : m_resource(NULL), m_unk4(0) {}
        Entry(Resource* resource, u32 unk4) : m_resource(resource), m_unk4(unk4) {}

        Resource* m_resource;
        u32 m_unk4;
    };
    typedef SmallVector<Entry, 1, 5> Entries;

    static u32 Main(void* loader);
    u32 Run();
    void LoadAll();
    void TakeQueue();
    void Sort(Entries& entries);
    static bbool IsPrepared(Resource* x);
    static bbool LoadPrepared(Resource* x);
    void FinishReads();
    void StartReading(Resource* x);
    void LoadNow(Resource* x);
    void AddDone(Resource* x);
    void UpdateDone();

    Mutex m_queueMutex;
    SmallVector<Resource*, 1, 5> m_queue;  // that will be loaded or unloaded
    Mutex m_doneMutex;
    SmallVector<Resource*, 1, 5> m_done;
    Entries m_entries;  // that are being loaded or unloaded
    Vector<Resource*> m_read;
    Thread* m_thread;
    volatile bbool m_stop;
    ResourceLoaderSettings m_settings;
    u32 m_reader;
    Event m_hasWork;
    volatile u32 m_leftCount;
    volatile u32 m_count;
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_LOADER_H
