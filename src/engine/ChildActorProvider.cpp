#include "ActorProviders.h"
#include "Actor.h"
#include "ActorBinding.h"
#include "Engine.h"
#include "HandleTable.h"

namespace engine {

static bbool IsNamed(const String8& name, const String8& x);

ObjectReference ChildActorProvider::FindActor(const ObjectPath& path)
{
    ObjectReference actor = ObjectReference();
    if (m_actor.GetAs<Actor>())
    {
        if (path.GetLevels().size() == 0)
        {
            actor = Find(path.GetName(), m_actor);
        }
        else
        {
            String8 text;
            path.GetText(text);
            actor = Find(text, m_actor);
        }
    }
    if (!actor.GetAs<Actor>())
    {
        if (Actor* found = g_unkD870->FindActor(path.GetName()))
            actor = found->GetHandle();
    }
    return actor;
}

// Searches the actor and what is below it, but not below other actors that
// have the component
ObjectReference ChildActorProvider::Find(const String8& name, ActorReference reference) const
{
    Actor* actor = reference.GetAs<Actor>();
    if (IsNamed(actor->GetName(), name))
        return reference;
    if (m_actor.GetAs<Actor>() != actor && actor->HasComponent<Unk3E2B7D2C>())
        return ObjectReference();
    const Vector<ObjectReference>& children = actor->GetChildren().GetAll();
    for (u32 i = 0; i < children.size(); ++i)
    {
        ObjectReference found = Find(name, children[i]);
        if (found.GetAs<Actor>())
            return found;
    }
    return ObjectReference();
}

// Compares the part of the name before the @
static bbool IsNamed(const String8& name, const String8& x)
{
    const char* a = name.CStr();
    const char* b = x.CStr();
    while (*a != '@' && *a != '\0' && *b != '\0')
    {
        if (*a != *b)
            return 0;
        ++a;
        ++b;
    }
    return (*a == '@' || *a == '\0') && *b == '\0';
}

}  // namespace engine
