#ifndef ENGINE_SPAWN_INFO_H
#define ENGINE_SPAWN_INFO_H

#include "Archive.h"
#include "ObjectReference.h"
#include "Path.h"
#include "Pickable.h"
#include "String8.h"
#include "Vec.h"

namespace engine {

class Actor;

// What an actor is made from. All names are guesses
struct SpawnInfo {
    SpawnInfo()
        : m_position(Vec3::c_zero), m_angle(0.0f), m_flip(0), m_resources(NULL), m_actor(NULL), m_data(0),
          m_isBackground(1), m_isLoaded(1), m_keepsDepth(1), m_isSaved(0), m_isDisabled(0), m_updateMode(6),
          m_referenceCount(0)
    {
    }

    String8 m_name;
    Vec3 m_position;
    f32 m_angle;
    bbool m_flip;
    Path m_path;
    Path m_scenePath;  // if the actor holds a scene
    Pickable::ResourceSet* m_resources;
    ObjectReference m_scene;
    Actor* m_actor;
    Archive m_data;  // the actor itself, instead of a path
    u32 m_isBackground : 1;  // doesn't wait until the actor is there
    u32 m_isLoaded : 1;
    u32 m_keepsDepth : 1;
    u32 m_isSaved : 1;
    u32 m_isDisabled : 1;
    ObjectReference m_parent;
    u32 m_updateMode;
    s32 m_referenceCount;
};

// Deletes the info with the last reference to it
class SpawnInfoReference {
public:
    // Makes the info, too
    static SpawnInfoReference Create();
    SpawnInfoReference(const SpawnInfoReference& x);
    explicit SpawnInfoReference(SpawnInfo* info);
    ~SpawnInfoReference();

    SpawnInfo* Get() const { return m_info; }
    SpawnInfo* operator->() const { return m_info; }

private:
    SpawnInfo* m_info;
};

}  // namespace engine

#endif  // ENGINE_SPAWN_INFO_H
