#ifndef ENGINE_ACTOR_PROVIDERS_H
#define ENGINE_ACTOR_PROVIDERS_H

#include "ActorReference.h"
#include "Clip.h"

namespace engine {

class Pickable;
class Scene;

// Follows the path from the scene, or gives NULL. The names here are guesses
Pickable* FindObject(Scene* scene, const ObjectPath& path);

// Finds actors in the scene of an actor, or in all scenes.
class SceneActorProvider : public ActorProvider {
public:
    SceneActorProvider() {}

    virtual ObjectReference FindActor(const ObjectPath& path);

    void SetActor(const ObjectReference& actor) { m_actor = actor; }

private:
    ObjectReference m_actor;
};

// Finds the actors that belong to an actor
class ChildActorProvider : public ActorProvider {
public:
    virtual ObjectReference FindActor(const ObjectPath& path);

private:
    // A component that isn't known yet
    struct Unk3E2B7D2C : public ActorComponent {
        static const u32 c_id = 0x3E2B7D2C;
    };

    ObjectReference Find(const String8& name, ActorReference reference) const;

    ActorReference m_actor;
};

// Finds actors in the scene of an actor. For a part of the user interface it
// gives the actor that the part belongs to
class UIActorProvider : public ActorProvider {
public:
    virtual ObjectReference FindActor(const ObjectPath& path);

private:
    Actor* m_actor;
};

// Finds actors in the scene of an actor
class SimpleActorProvider : public ActorProvider {
public:
    virtual ObjectReference FindActor(const ObjectPath& path);

private:
    Actor* m_actor;
};

}  // namespace engine

#endif  // ENGINE_ACTOR_PROVIDERS_H
