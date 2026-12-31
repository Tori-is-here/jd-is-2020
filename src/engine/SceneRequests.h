#ifndef ENGINE_SCENE_REQUESTS_H
#define ENGINE_SCENE_REQUESTS_H

#include "Archive.h"
#include "Path.h"
#include "SpawnInfo.h"
#include "Vec.h"
#include "Vector.h"

namespace engine {

class Pickable;
class World;

// Something that is loaded in the background. Its class isn't known yet
class LoadTask {
public:
    virtual ~LoadTask();
    virtual void Load() = 0;

    u8 m_unk4[0x18];
    class SharedTemplate* m_template;
    bbool m_isLoading;
};

// Where a world comes from. All names in this file are guesses
struct WorldRequest {
    Path m_path;
    World* m_world;
    Vec3 m_position;
    f32 m_angle;
    Vec2 m_scale;
    Archive m_data;  // the scene itself, instead of a path
    u32 m_isImmediate : 1;
    u32 m_unk4C_1 : 1;
    u32 m_flip : 1;
    bbool m_isLoaded;
};

// What the thread for the scenes has to do
class SceneRequests {
public:
    SceneRequests();
    ~SceneRequests();

    SceneRequests& operator+=(const SceneRequests& x);
    // Also takes them away from the other one
    SceneRequests& Take(SceneRequests& x);

    void AddWorld(const WorldRequest& x);
    void RemoveWorld(World* x);
    void AddActor(const SpawnInfoReference& x);
    void RemoveObject(Pickable* x);
    void Clear();

    bbool HasRequests() const { return m_hasRequests; }

    Vector<WorldRequest> m_worlds;
    Vector<World*> m_removedWorlds;
    Vector<SpawnInfoReference> m_actors;
    Vector<Pickable*> m_removedObjects;
    Vector<LoadTask*> m_tasks;
    bbool m_hasRequests;
};

}  // namespace engine

#endif  // ENGINE_SCENE_REQUESTS_H
