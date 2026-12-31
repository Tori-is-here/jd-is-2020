#include "ResourceLoader.h"

#include "Engine.h"
#include "Memory.h"

namespace engine {

ResourceLoader::ResourceLoader(const ResourceLoaderSettings& settings)
    : m_thread(NULL), m_stop(0), m_settings(settings), m_reader(u32(-1)), m_leftCount(0), m_count(0)
{
    m_queueMutex.Init();
    m_doneMutex.Init();
    m_hasWork.Init("ResourceLoaderHasWorkEvent", 1);
    m_hasWork.Reset();
}

ResourceLoader::~ResourceLoader()
{
    m_hasWork.Shutdown();
    m_doneMutex.Shutdown();
    m_queueMutex.Shutdown();
}

void ResourceLoader::Start()
{
    if (!m_thread)
        m_thread = GetThreadManager()->Create(Main, this, &g_threadInfo[m_settings.m_thread]);
}

void ResourceLoader::Stop(bbool now)
{
    if (m_thread)
    {
        m_stop = 1;
        m_hasWork.Set();
        if (!now && GetInput() && !GetInput()->Unk40())
        {
            m_thread->Join(NULL);
            GetThreadManager()->Destroy(m_thread);
        }
        else
            m_thread->Terminate();
        m_thread = NULL;
    }
}

void ResourceLoader::Update() { UpdateDone(); }

void ResourceLoader::Load(Resource* x)
{
    ScopedLock lock(m_queueMutex);
    x->SetState(ResourceState_Loading);
    m_queue.Add(x);
    m_hasWork.Set();
}

void ResourceLoader::Unload(Resource* x)
{
    ScopedLock lock(m_queueMutex);
    x->SetState(ResourceState_Unloading);
    x->m_isLoaded = 0;
    m_queue.Add(x);
    m_hasWork.Set();
}

u32 ResourceLoader::Main(void* loader)
{
    ResourceLoader* self = static_cast<ResourceLoader*>(loader);
    char name[32];
    Format(name, sizeof(name), "ResourceLoadWorker_%u", self->m_settings.m_thread);
    name[sizeof(name) - 1] = '\0';
    return self->Run();
}

u32 ResourceLoader::Run()
{
    MemoryManager::Get()->SetUnk998(1);
    m_reader = GetUnk2DC()->m_unk4.Open();
    while (!m_stop)
    {
        ResetThreadMemory();
        LoadAll();
    }
    GetUnk2DC()->m_unk4.Close(m_reader);
    m_reader = u32(-1);
    return 0;
}

void ResourceLoader::LoadAll()
{
    m_hasWork.Wait();
    if (m_stop)
        return;
    TakeQueue();
    u32 count = m_entries.GetSize();
    m_leftCount = count;
    m_count = count;
    if (m_settings.m_isDisc)
        GetFileServer()->Unk80();
    if (m_settings.m_isSorted)
        Sort(m_entries);
    Entry* i = m_entries.begin();
    Entry* end = m_entries.end();
    for (; i != end && !m_stop; ++i)
    {
        Resource* x = i->m_resource;
        if (x->m_state == ResourceState_Loading)
        {
            if (IsPrepared(x))
            {
                if (LoadPrepared(x))
                    AddDone(x);
            }
            else if (i->m_unk4)
                StartReading(x);
            else
                LoadNow(x);
        }
        else if (x->m_state == ResourceState_Unloading)
        {
            x->Unload();
            AddDone(x);
        }
        --m_leftCount;
        FinishReads();
    }
    if (m_settings.m_isDisc)
        GetFileServer()->Unk84();
    if (!m_stop)
    {
        GetUnk2DC()->m_unk4.Wait(m_reader);
        FinishReads();
        g_engine.m_packs->Unk2ED230();
    }
    m_entries.Clear();
}

void ResourceLoader::TakeQueue()
{
    ScopedLock lock(m_queueMutex);
    m_entries.Resize(m_queue.GetSize());
    Resource** i = m_queue.begin();
    Resource** end = m_queue.end();
    Entry* to = m_entries.begin();
    for (; i != end; ++i)
    {
        to->m_resource = *i;
        to->m_unk4 = 0;
        ++to;
    }
    m_queue.Clear();
}

#pragma inline_depth(6)
// Sorts them by their places on the disc
void ResourceLoader::Sort(Entries& entries)
{
    u32 count = entries.GetSize();
    Vector<PackRequest> requests(count, PackRequestAllocator().SetMemoryId(115));
    Vector<PackRequest*> sorted;
    sorted.Reserve(count);
    Entry* i = entries.begin();
    Entry* end = entries.end();
    VectorBase<PackRequest>::Iterator request = requests.begin();
    for (; i != end; ++i, ++request)
    {
        request->m_unk10 = 0;
        request->m_path = i->m_resource->GetFilePath();
        request->m_unk30 = 0;
        sorted.push_back(&*request);
    }
    g_engine.m_packs->Sort(sorted);
    {
        Entries old(entries);
        entries.Clear();
        VectorBase<PackRequest*>::Iterator last = sorted.end();
        for (VectorBase<PackRequest*>::Iterator i = sorted.begin(); i != last; ++i)
        {
            PackRequest* const& x = *i;
            u32 place = x->m_unk38;
            entries.Add(Entry(old[x - &requests[0]].m_resource, place));
        }
    }
}

#pragma inline_depth(smart)
// Whether a function of the game has its data already
bbool ResourceLoader::IsPrepared(Resource* x)
{
    bbool result = 0;
    if (x->Unk30() && !x->HasNoFile() && GetResources()->IsPrepared(x->m_key))
        result = 1;
    return result;
}

// Returns whether it is done
bbool ResourceLoader::LoadPrepared(Resource* x)
{
    x->SetState(ResourceState_Busy);
    bbool done = 1;
    u32 pending = 0;
    if (!GetResources()->LoadPrepared(x->m_key, pending, 0))
        x->SetState(ResourceState_Failed);
    else if (pending)
        done = 0;
    return done;
}

// Loads those whose files have been read
void ResourceLoader::FinishReads()
{
    GetUnk2DC()->m_unk4.TakeDone(m_reader, m_read);
    VectorBase<Resource*>::Iterator end = m_read.end();
    for (VectorBase<Resource*>::Iterator i = m_read.begin(); i != end; ++i)
        LoadNow(*i);
    m_read.clear();
}

void ResourceLoader::StartReading(Resource* x)
{
    BaseFile* file = g_engine.m_packs->Open(x->GetFilePath(), 1);
    if (file)
    {
        if (!GetUnk2DC()->Read(m_reader, x->GetFilePath(), file, x))
            GetFileServer()->Close(file);
    }
    else
    {
        x->SetState(ResourceState_Failed);
        AddDone(x);
    }
}

void ResourceLoader::LoadNow(Resource* x)
{
    if (x->m_loadingUserCount)
    {
        if (!x->Load())
            x->SetState(ResourceState_Failed);
    }
    else
        x->SetState(ResourceState_None);
    AddDone(x);
}

void ResourceLoader::AddDone(Resource* x)
{
    ScopedLock lock(m_doneMutex);
    m_done.Add(x);
}

void ResourceLoader::UpdateDone()
{
    ScopedLock lock(m_doneMutex);
    Resource** i = m_done.begin();
    Resource** end = m_done.end();
    for (; i != end; ++i)
    {
        Resource* x = *i;
        switch (x->m_state)
        {
        case ResourceState_Loading:
            x->m_isLoaded = 1;
            x->SetState(ResourceState_None);
            break;
        case ResourceState_Unloading:
            x->SetState(ResourceState_None);
            break;
        case ResourceState_Busy:
            x->SetState(ResourceState_None);
            Load(x);
            break;
        }
    }
    m_done.Clear();
}

}  // namespace engine
