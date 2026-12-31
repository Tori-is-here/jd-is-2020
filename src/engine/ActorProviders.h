#ifndef ENGINE_ACTOR_PROVIDERS_H
#define ENGINE_ACTOR_PROVIDERS_H

#include "Clip.h"

namespace engine {

// Finds actors in the scene of an actor, or in all scenes. The name is a guess
class SceneActorProvider : public ActorProvider {
public:
    SceneActorProvider() {}

    virtual ObjectReference FindActor(const ObjectPath& path);

    void SetActor(const ObjectReference& actor) { m_actor = actor; }

private:
    ObjectReference m_actor;
};

}  // namespace engine

#endif  // ENGINE_ACTOR_PROVIDERS_H
