#include "WorldManager.h"

#include "Actor.h"
#include "CameraController.h"
#include "Engine.h"
#include "ObjectStates.h"
#include "Scene.h"
#include "SceneLoader.h"
#include "SubSceneActor.h"
#include "SystemAdapter.h"
#include "World.h"

namespace engine {

// These are in files that aren't written yet
void CopyResources(Pickable::ResourceSet* from, Pickable::ResourceSet* to);
void Unk2C4BEC();

WorldManager::WorldManager() : m_loader(NULL)
{
    m_mutex.Init();
    m_objectsMutex.Init();
}

WorldManager::~WorldManager()
{
    m_mutex.Shutdown();
    m_objectsMutex.Shutdown();
}

void WorldManager::Init()
{
    m_loader = new (MemoryId_Thread) SceneLoader;
    m_loader->Start();
}

void WorldManager::WaitForAll()
{
    if (m_loader)
    {
        SendRequests();
        m_loader->WaitForAll();
        if (m_loadedWorlds.size() || m_loadedActors.size() || m_doneTasks.size())
            FinishLoaded();
        while (m_removedObjects.size() || m_removedWorlds.size() || m_removedTasks.size())
        {
            FinishLoaded();
            ProcessRemovals(1);
        }
    }
}

World* WorldManager::CreateWorld(WorldRequest& request)
{
    World* world = new (MemoryId_Scene) World;
    world->SetPosition(request.m_position);
    world->SetAngle(request.m_angle);
    world->SetScale(request.m_scale);
    world->SetFlip(request.m_flip);
    request.m_world = world;
    LoadWorld(request);
    return world;
}

bbool WorldManager::LoadWorld(const WorldRequest& request)
{
    World* world = request.m_world;
    if (request.m_isImmediate)
    {
        Scene* scene = CreateScene(request.m_path, world);
        if (scene)
            world->AddScene(scene);
        AddWorld(world);
        world->Load();
        world->Start();
    }
    else
    {
        world->SetPath(request.m_path);
        world->SetLoading(1);
        m_requests.AddWorld(request);
    }
    return 1;
}

void WorldManager::DeleteWorld(World* world)
{
    if (world->IsLoaded())
        RemoveWorld(world);
    if (world->IsLoading())
        m_removedWorlds.push_back(world);
    else
        DeleteNow(world);
}

Actor* WorldManager::Spawn(const SpawnInfoReference& reference)
{
    SpawnInfo* info = reference.Get();
    if (info->m_path.IsDefault() && !info->m_data.GetSize())
        return NULL;
    Actor* actor = new Actor;
    StartSpawn(actor, reference);
    return actor;
}

Actor* WorldManager::SpawnScene(const SpawnInfoReference& reference)
{
    SpawnInfo* info = reference.Get();
    Path path = GetUnk300()->m_paths.Find("subsceneactor");
    SubSceneActor* actor = ::new (MemoryId_Game) SubSceneActor;
    actor->SetDepthForced(1);
    info->m_path = path;
    StartSpawn(actor, reference);
    return actor;
}

void WorldManager::StartSpawn(Actor* actor, const SpawnInfoReference& reference)
{
    SpawnInfo* info = reference.Get();
    info->m_actor = actor;
    actor->SetRemoved(1);
    Scene* scene = info->m_scene.IsValid() ? static_cast<Scene*>(HandleTable::Get(info->m_scene)) : NULL;
    World* world = scene ? scene->GetWorld() : NULL;
    actor->SetInitialTransform(info->m_position, info->m_angle, info->m_flip, info->m_keepsDepth);

    NewActor x;
    x.m_actor = actor;
    x.m_world = world ? ObjectReference(world->GetHandle()) : ObjectReference();
    m_newActors.push_back(x);
    m_requests.AddActor(reference);
    if (!info->m_isBackground)
    {
        SendRequests();
        while (actor->IsRemoved())
            FinishLoaded();
    }
}

void WorldManager::ProcessRemovals(bbool all)
{
    RemoveObjects(all);
    {
        u32 count = m_removedWorlds.size();
        for (u32 i = 0; i < count;)
        {
            World* world = m_removedWorlds[i];
            if (world->IsLoading())
                ++i;
            else
            {
                DeleteNow(world);
                m_removedWorlds.RemoveFast(i);
                --count;
            }
        }
    }
    {
        u32 i = 0;
        u32 count = m_removedTasks.size();
        while (i < count)
        {
            LoadTask* task = m_removedTasks[i];
            if (task->m_isLoading)
                ++i;
            else
            {
                g_engine.m_resources->ReleaseTemplate(task->m_template->GetPath(), ObjectReference());
                delete task;
                m_removedTasks.RemoveFast(i);
                --count;
            }
        }
    }
}

static inline bbool IsCellReady(const Pickable* object)
{
    const Cell* cell = object->GetCell();
    bbool result = 1;
    if (cell && !cell->IsUnkC_2())
        result = 0;
    return result;
}

void WorldManager::RemoveObjects(bbool all)
{
    f64 start = GetSystem()->GetSeconds();
    f64 now = start;
    u32 count = m_removedObjects.size();
    for (u32 i = 0; i < count && now - start < 0.005; now = GetSystem()->GetSeconds())
    {
        Pickable* object = m_removedObjects[i];
        if (object->IsRemoved() || (object->Unk48() && !all))
            ++i;
        else if (IsCellReady(object))
        {
            if (object->GetScene())
                object->GetScene()->Remove(object, 1);
            m_removedObjects.RemoveFast(i);
            --count;
        }
        else
        {
            RemoveNow(object);
            m_removedObjects.RemoveFast(i);
            --count;
        }
    }
}

void WorldManager::Remove(Pickable* object, bbool isLater)
{
    if (object->IsRemoved() || object->Unk48() || isLater)
        RemoveLater(object);
    else
        RemoveNow(object);
}

void WorldManager::RemoveNow(Pickable* object)
{
    SubSceneActor* actor = DynamicCast<SubSceneActor>(object, SubSceneActor::c_id);
    if (actor)
    {
        World* world = actor->GetWorld();
        if (world)
        {
            m_actors.clear();
            m_actors.push_back(actor);
            for (u32 i = 0; i < m_actors.size(); ++i)
            {
                Scene* scene = m_actors[i]->GetSubScene();
                if (scene)
                {
                    world->RemoveScene(scene);
                    const Vector<SubSceneActor*>& subScenes = scene->GetSubScenes();
                    u32 j = 0;
                    u32 count = subScenes.size();
                    if (count)
                    {
                        for (; j < count; ++j)
                        {
                            SubSceneActor* other = subScenes[j];
                            if (other)
                                m_actors.push_back(other);
                        }
                    }
                }
            }
        }
    }
    m_actors.clear();
    object->SetScene(NULL);
    if (object->IsStarted())
        object->Stop(0);
    m_requests.RemoveObject(object);
}

void WorldManager::DeleteNow(World* world)
{
    if (world->IsStarted())
    {
        world->SetActive(0);
        world->Stop();
        world->RemoveNow();
    }
    else
        world->SetStopping(1);
    m_requests.RemoveWorld(world);

    u32 count = m_newActors.size();
    for (u32 i = 0; i < count; ++i)
    {
        if (m_newActors[i].m_world == world->GetHandle())
            m_newActors[i].m_actor->Remove();
    }
}

void WorldManager::RemoveLater(Pickable* object)
{
    if (m_removedObjects.FindIndex(object) == -1)
        m_removedObjects.push_back(object);
}

void WorldManager::AddWorld(World* world) { m_worlds.Add(world); }

bbool WorldManager::RemoveWorld(World* world)
{
    bbool result = 0;
    s32 i = m_worlds.Find(world);
    if (i >= 0)
    {
        m_worlds.RemoveAt(i);
        result = 1;
    }
    return result;
}

void WorldManager::BeginFrame()
{
    for (u32 i = 0; i < 2; ++i)
    {
        Vector<View*>& views = View::GetViews(i);
        for (u32 j = 0; j < views.size(); ++j)
        {
            View* view = views[j];
            if (view->m_enabled && view->GetCamera())
                view->GetCamera()->Unk24F0E4();
        }
    }
}

void WorldManager::EndFrame()
{
    m_cells.EndFrame();
    u32 count = m_worlds.GetSize();
    for (u32 i = 0; i < count; ++i)
        m_worlds[i]->RemoveNow();
}

void WorldManager::AddCell(Pickable* object) { m_cells.Add(object); }

void WorldManager::RemoveCell(Pickable* object) { m_cells.Remove(object); }

void WorldManager::ActivateCell(Pickable* object, bbool unk) { m_cells.Activate(object, unk); }

void WorldManager::DeactivateCell(Pickable* object) { m_cells.Deactivate(object); }

void WorldManager::Update(f32 time)
{
    FinishLoaded();
    SendRequests();
    ProcessRemovals(0);
    g_engine.m_states->GetUnk10().Update(time);
    m_cells.Update(time);
    for (u32 i = 0; i < m_worlds.GetSize(); ++i)
    {
        World* world = m_worlds[i];
        if (world->IsActive() && world->IsUnk2C_3())
            world->Unk33AA44(time);
    }
    Unk2C4BEC();
    CameraControllerManager::Update(CameraControllerManager::Camera_Both, time);
}

void WorldManager::FinishLoaded()
{
    ScopedLock lock(m_mutex);
    {
        u32 count = m_loadedWorlds.size();
        for (u32 i = 0; i < count; ++i)
            FinishWorld(m_loadedWorlds[i]);
        m_loadedWorlds.clear();
    }
    FinishActors();
    {
        u32 count = m_doneTasks.size();
        for (u32 i = 0; i < count; ++i)
            m_doneTasks[i]->m_isLoading = 0;
        m_doneTasks.clear();
    }
}

void WorldManager::FinishActors()
{
    f64 start = GetSystem()->GetSeconds();
    f64 now = start;
    u32 count = 0;
    Queue<SpawnInfoReference>::Iterator i = m_loadedActors.begin();
    Queue<SpawnInfoReference>::Iterator end = m_loadedActors.end();
    while (i != end && now - start < 0.003)
    {
        FinishActor(*i);
        now = GetSystem()->GetSeconds();
        ++count;
        ++i;
    }
    m_loadedActors.erase(m_loadedActors.begin(), count);
}

void WorldManager::SendRequests()
{
    if (m_requests.HasRequests())
        m_loader->Add(&m_requests);
}

void WorldManager::Draw()
{
    m_cells.Draw();
    for (u32 i = 0; i < m_worlds.GetSize(); ++i)
    {
        World* world = m_worlds[i];
        if (world->IsActive() && world->IsUnk2C_3())
            world->Unk33AA68();
    }
}

void WorldManager::OnWorldLoaded(World* world)
{
    ScopedLock lock(m_mutex);
    m_loadedWorlds.push_back(world);
}

void WorldManager::OnActorLoaded(const SpawnInfoReference& info)
{
    ScopedLock lock(m_mutex);
    m_loadedActors.push_back(info);
}

void WorldManager::OnTaskDone(LoadTask* task)
{
    ScopedLock lock(m_mutex);
    m_doneTasks.push_back(task);
}

void WorldManager::FinishWorld(World* world)
{
    if (world->IsLoaded() && m_removedWorlds.FindIndex(world) == -1)
    {
        AddWorld(world);
        world->Start();
        Scene* scene = world->GetFirstScene();
        if (scene)
        {
            for (u32 i = 0; i < m_listeners.GetSize(); ++i)
                m_listeners[i]->OnSceneStarted(scene);
        }
    }
    world->SetLoading(0);
}

void WorldManager::FinishActor(const SpawnInfoReference& reference)
{
    SpawnInfo* info = reference.Get();
    Actor* actor = info->m_actor;
    if (m_removedObjects.FindIndex(actor) == -1)
    {
        if (!actor->IsRemoving() && info->m_resources)
            CopyResources(info->m_resources, actor->GetResources());

        void* sceneObject = info->m_scene.Get();
        Scene* scene = static_cast<Scene*>(sceneObject);
        if (scene)
        {
            World* world = scene->GetWorld();
            SubSceneActor* object = DynamicCast<SubSceneActor>(actor, SubSceneActor::c_id);
            if (object)
            {
                Scene* subScene = object->GetSubScene();
                Vector<Scene*> scenes;
                if (subScene && !subScene->GetWorld())
                {
                    scenes.push_back(subScene);
                    while (scenes.size())
                    {
                        Scene* x = scenes[0];
                        scenes.RemoveAt(0);
                        world->AddScene(x);
                        for (u32 i = 0; i < x->GetSubScenes().size(); ++i)
                        {
                            Scene* other = x->GetSubScenes()[i]->GetSubScene();
                            if (other)
                                scenes.push_back(other);
                        }
                    }
                }
            }
            scene->Add(actor);
        }
        else if (actor->IsLoadStarted())
            actor->Start(0);
    }

    for (u32 i = 0; i < m_newActors.size(); ++i)
    {
        if (m_newActors[i].m_actor == actor)
        {
            m_newActors.SwapRemove(i);
            break;
        }
    }
    actor->SetRemoved(0);
}

void WorldManager::RemoveScene(Scene* scene)
{
    for (u32 i = 0; i < m_listeners.GetSize(); ++i)
        m_listeners[i]->OnSceneRemoved(scene);
}

void WorldManager::OnActivated(Scene* scene, Pickable* object)
{
    for (u32 i = 0; i < m_listeners.GetSize(); ++i)
        m_listeners[i]->OnObjectActivated(scene, object);
}

void WorldManager::OnDeactivated(Scene* scene, Pickable* object)
{
    for (u32 i = 0; i < m_listeners.GetSize(); ++i)
        m_listeners[i]->OnObjectDeactivated(scene, object);
}

void WorldManager::Shutdown()
{
    u32 count = m_worlds.GetSize();
    for (u32 i = 0; i < count; ++i)
        m_worlds[i]->SetActive(0);
    while (m_worlds.GetSize())
        DeleteWorld(static_cast<const WorldManager*>(this)->m_worlds[0]);

    if (m_loader)
    {
        if (m_loadedWorlds.size() || m_loadedActors.size() || m_doneTasks.size())
            FinishLoaded();
        SendRequests();
        while (m_removedObjects.size() || m_removedWorlds.size() || m_removedTasks.size())
        {
            FinishLoaded();
            ProcessRemovals(1);
        }
        SendRequests();
        g_engine.m_states->GetUnk10().Clear();
        while (m_removedObjects.size() || m_removedWorlds.size() || m_removedTasks.size())
        {
            FinishLoaded();
            ProcessRemovals(1);
        }
        SendRequests();
        m_loader->Stop(0);
        delete m_loader;
        m_loader = NULL;
    }
}

void WorldManager::StopLoading()
{
    if (m_loader)
        m_loader->Stop(1);
}

void WorldManager::Register(Pickable* object)
{
    m_objectsMutex.Lock();
    m_objects.Insert(Pair<u32, Pickable*>(object->GetNameId(), object));
    m_objectsMutex.Unlock();
}

void WorldManager::Unregister(Pickable* object)
{
    typedef MultiMap<u32, Pickable*> Objects;

    m_objectsMutex.Lock();
    Objects::Range range = m_objects.FindRange(object->GetNameId());
    while (range.m_first != range.m_second)
    {
        Objects::Iterator i = range.m_first;
        if (i->m_second == object)
        {
            m_objects.erase(i);
            m_objectsMutex.Unlock();
            return;
        }
        range.m_first = ++i;
    }

    // Its name has changed
    Objects::Iterator end = m_objects.GetEnd();
    Objects::Iterator i = m_objects.GetBegin();
    while (i != end)
    {
        if (i->m_second == object)
            i = m_objects.erase(i);
        else
            ++i;
    }
    m_objectsMutex.Unlock();
}

bbool WorldManager::HasNewActors(const World* world) const
{
    for (u32 i = 0; i < m_newActors.size(); ++i)
    {
        if (m_newActors[i].m_world == world->GetHandle())
            return 1;
    }
    return 0;
}

}  // namespace engine
