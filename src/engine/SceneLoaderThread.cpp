#include "SceneLoader.h"

#include "Engine.h"
#include "ThreadManager.h"
#include "WorldManager.h"

namespace engine {

// It isn't known what this is for
static Map<u32, void*> s_unk7AAAE8;

SceneLoader::SceneLoader() : m_thread(NULL), m_isStopping(false), m_isBusy(0)
{
    m_mutex.Init();
    m_event.Init("AsyncScnLoaderTh_Event", 1);
    m_done.Init("AsyncScnLoaderTh_EndLoopEvent", 0);
    m_exit.Init("AsyncScnLoaderTh_ExitEvent", 0);
    m_done.Reset();
}

SceneLoader::~SceneLoader()
{
    m_exit.Shutdown();
    m_done.Shutdown();
    m_event.Shutdown();
    m_mutex.Shutdown();
}

void SceneLoader::Start() { m_thread = GetThreadManager()->Create(Main, this, &g_threadInfo[4]); }

void SceneLoader::WaitForAll()
{
    if (m_thread)
    {
        m_done.Wait();
        m_done.Reset();
        m_event.Set();
        m_done.Wait();
    }
}

void SceneLoader::Stop(bbool isNow)
{
    if (m_thread)
    {
        if (!isNow)
            WaitForAll();
        m_isStopping = true;
        m_event.Set();
        if (isNow)
            m_thread->Terminate();
        else
            m_exit.Wait();
        m_thread = NULL;
    }
}

void SceneLoader::Add(SceneRequests* requests)
{
    ScopedLock lock(&m_mutex);
    m_waiting += *requests;
    if (m_waiting.HasRequests())
    {
        m_done.Reset();
        requests->Clear();
        m_event.Set();
    }
}

u32 SceneLoader::Main(void* loader)
{
    static_cast<SceneLoader*>(loader)->Run();
    return 0;
}

void SceneLoader::Run()
{
    m_done.Set();
    while (!m_isStopping)
    {
        m_event.Wait();
        m_done.Reset();
        if (m_isStopping)
        {
            ScopedLock lock(&m_mutex);
            m_waiting.Clear();
        }
        else
        {
            {
                ScopedLock lock(&m_mutex);
                m_current.Take(m_waiting);
                m_waiting.Clear();
            }
            ResetThreadMemory();
            if (!m_isBusy)
            {
                m_isBusy = 1;
                GetFileServer()->Unk80();
            }
            DeleteObjects();
            DeleteWorlds();
            LoadWorlds();
            LoadActors();
            DoTasks();
            if (!GetWorldManager()->HasRequests() && !m_waiting.HasRequests())
            {
                GetFileServer()->Unk84();
                m_isBusy = 0;
            }
            m_current.Clear();
        }
        m_done.Set();
    }
    m_exit.Set();
}

void SceneLoader::LoadWorlds()
{
    u32 count = m_current.m_worlds.size();
    for (u32 i = 0; i < count && !m_isStopping; ++i)
    {
        WorldRequest& request = m_current.m_worlds[i];
        LoadWorld(&request);
        GetWorldManager()->OnWorldLoaded(request.m_world);
    }
}

void SceneLoader::LoadActors()
{
    u32 count = m_current.m_actors.size();
    for (u32 i = 0; i < count && !m_isStopping; ++i)
    {
        const SpawnInfoReference& info = m_current.m_actors[i];
        if (LoadActor(info))
            GetWorldManager()->OnActorLoaded(info);
    }
}

void SceneLoader::DoTasks()
{
    u32 count = m_current.m_tasks.size();
    for (u32 i = 0; i < count && !m_isStopping; ++i)
    {
        LoadTask* task = m_current.m_tasks[i];
        task->Load();
        GetWorldManager()->OnTaskDone(task);
    }
}

void SceneLoader::DeleteObjects()
{
    u32 count = m_current.m_removedObjects.size();
    for (u32 i = 0; i < count && !m_isStopping; ++i)
        DeleteObject(m_current.m_removedObjects[i]);
}

void SceneLoader::DeleteWorlds()
{
    u32 count = m_current.m_removedWorlds.size();
    for (u32 i = 0; i < count && !m_isStopping; ++i)
        DeleteWorld(m_current.m_removedWorlds[i]);
}

}  // namespace engine
