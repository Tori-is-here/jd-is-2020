#include "ActorProviders.h"
#include "Actor.h"
#include "Engine.h"
#include "UIComponent.h"

namespace engine {

ObjectReference UIActorProvider::FindActor(const ObjectPath& path)
{
    if (m_actor)
    {
        Pickable* object = FindObject(m_actor->GetScene(), path);
        if (object && object->GetType() == BaseObject::Type_Actor)
        {
            UIComponent* component = static_cast<Actor*>(object)->GetComponent<UIComponent>();
            if (component && component->GetUnk18())
                return component->GetUnk18()->GetActor()->GetHandle();
            return object->GetHandle();
        }
    }
    if (Actor* actor = g_unkD870->FindActor(path.GetName()))
        return actor->GetHandle();
    return ObjectReference();
}

}  // namespace engine
