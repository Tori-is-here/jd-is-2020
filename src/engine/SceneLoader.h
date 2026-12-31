#ifndef ENGINE_SCENE_LOADER_H
#define ENGINE_SCENE_LOADER_H

#include "Path.h"
#include "SceneRequests.h"
#include "SpawnInfo.h"
#include "Thread.h"

namespace engine {

class Scene;
class World;

// These run in the thread for the scenes. All names in this file are guesses
Scene* CreateScene(const Path& path, World* world);
void LoadWorld(WorldRequest* request);
// Returns whether the actor is ready to be used
bbool LoadActor(const SpawnInfoReference& info);
void DeleteWorld(World* world);
void DeleteObject(Pickable* object);

// Loads and deletes scenes and actors in the background
class SceneLoader {
public:
    SceneLoader();
    ~SceneLoader();

    void Start();
    void WaitForAll();
    void Stop(bbool isNow);
    // Takes them away from the caller
    void Add(SceneRequests* requests);

private:
    static u32 Main(void* loader);

    void Run();
    void LoadWorlds();
    void LoadActors();
    void DoTasks();
    void DeleteObjects();
    void DeleteWorlds();

    Thread* m_thread;
    Mutex m_mutex;  // for the waiting requests
    Event m_event;  // there is something to do
    Event m_done;
    Event m_exit;
    volatile bool m_isStopping;
    bbool m_isBusy;
    SceneRequests m_waiting;
    SceneRequests m_current;
};

}  // namespace engine

#endif  // ENGINE_SCENE_LOADER_H
