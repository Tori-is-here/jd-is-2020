#ifndef ENGINE_ACTOR_REFERENCE_H
#define ENGINE_ACTOR_REFERENCE_H

#include "Actor.h"
#include "ObjectReference.h"

namespace engine {

// Refers to an actor that may be gone already
class ActorReference : public ObjectReference {
public:
    ActorReference() {}
    ActorReference(const ObjectReference& x) { SetValue(x.GetValue()); }
};

}  // namespace engine

#endif  // ENGINE_ACTOR_REFERENCE_H
