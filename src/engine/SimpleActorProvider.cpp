#include "ActorProviders.h"
#include "Actor.h"
#include "Engine.h"

namespace engine {

ObjectReference SimpleActorProvider::FindActor(const ObjectPath& path)
{
    if (m_actor)
    {
        Pickable* object = FindObject(m_actor->GetScene(), path);
        if (object && object->GetType() == BaseObject::Type_Actor)
        {
            Actor* actor = static_cast<Actor*>(object);
            if (actor)
                return actor->GetHandle();
        }
    }
    if (Actor* actor = g_unkD870->FindActor(path.GetName()))
        return actor->GetHandle();
    return ObjectReference();
}

}  // namespace engine
