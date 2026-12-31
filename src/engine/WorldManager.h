#ifndef ENGINE_WORLD_MANAGER_H
#define ENGINE_WORLD_MANAGER_H

#include "CellTree.h"
#include "MultiMap.h"
#include "ObjectReference.h"
#include "Queue.h"
#include "SceneRequests.h"
#include "Singleton.h"
#include "SmallVector.h"
#include "SpawnInfo.h"
#include "Thread.h"
#include "Vector.h"

namespace engine {

class Actor;
class Pickable;
class Scene;
class SceneLoader;
class SubSceneActor;
class World;

// Is told what happens to the scenes and their objects
class WorldListener {
public:
    virtual ~WorldListener();
    virtual void OnSceneStarted(Scene* scene) = 0;
    virtual void OnSceneRemoved(Scene* scene) = 0;
    virtual void OnObjectActivated(Scene* scene, Pickable* object) = 0;
    virtual void OnObjectDeactivated(Scene* scene, Pickable* object) = 0;
};

// Has all worlds. Loads them in the background, and adds actors to them while
// the game runs. Most names are guesses
class WorldManager : public Singleton<WorldManager> {
public:
    WorldManager();
    virtual ~WorldManager();

    void Init();
    // Until there is nothing more to load or to delete
    void WaitForAll();
    World* CreateWorld(WorldRequest& request);
    bbool LoadWorld(const WorldRequest& request);
    void DeleteWorld(World* world);
    // Returns NULL if it is not possible
    Actor* Spawn(const SpawnInfoReference& info);
    // The same, for an actor that holds a scene
    Actor* SpawnScene(const SpawnInfoReference& info);
    void Remove(Pickable* object, bbool isLater);

    void BeginFrame();
    void EndFrame();
    void AddCell(Pickable* object);
    void RemoveCell(Pickable* object);
    void ActivateCell(Pickable* object, bbool unk);
    void DeactivateCell(Pickable* object);
    void Update(f32 time);
    void Draw();

    // For the thread that loads them
    void OnWorldLoaded(World* world);
    void OnActorLoaded(const SpawnInfoReference& info);
    void OnTaskDone(LoadTask* task);

    void RemoveScene(Scene* scene);
    void OnActivated(Scene* scene, Pickable* object);
    void OnDeactivated(Scene* scene, Pickable* object);
    void Shutdown();
    void StopLoading();
    // For the objects of the scenes
    void Register(Pickable* object);
    void Unregister(Pickable* object);
    // Whether there are actors that will be added to it
    bbool HasNewActors(const World* world) const;

    CellTree& GetCells() { return m_cells; }
    const SmallVector<World*, 1, 5>& GetWorlds() const { return m_worlds; }
    bbool HasRequests() const;

private:
    // An actor that is loaded
    struct NewActor {
        Actor* m_actor;
        ObjectReference m_world;
    };

    void StartSpawn(Actor* actor, const SpawnInfoReference& info);
    void ProcessRemovals(bbool all);
    void RemoveObjects(bbool all);
    void RemoveNow(Pickable* object);
    void DeleteNow(World* world) NEVER_INLINE;
    void RemoveLater(Pickable* object);
    void AddWorld(World* world);
    bbool RemoveWorld(World* world);
    void FinishLoaded();
    void FinishActors();
    void SendRequests();
    void FinishWorld(World* world);
    void FinishActor(const SpawnInfoReference& info);

    SmallVector<World*, 1, 5> m_worlds;
    SmallVector<WorldListener*, 1, 5> m_listeners;
    Mutex m_mutex;  // for what the thread has done
    SceneRequests m_requests;
    Vector<World*> m_loadedWorlds;
    Queue<SpawnInfoReference> m_loadedActors;
    Vector<LoadTask*> m_doneTasks;
    Vector<Pickable*> m_removedObjects;
    Vector<World*> m_removedWorlds;
    Vector<LoadTask*> m_removedTasks;
    Vector<NewActor> m_newActors;
    Vector<SubSceneActor*> m_actors;  // while an actor with a scene is removed
    MultiMap<u32, Pickable*> m_objects;  // by the ids of their names
    Mutex m_objectsMutex;
    SceneLoader* m_loader;
    CellTree m_cells;
};

}  // namespace engine

#endif  // ENGINE_WORLD_MANAGER_H
