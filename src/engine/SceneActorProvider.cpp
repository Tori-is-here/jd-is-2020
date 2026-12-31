#include "ActorProviders.h"
#include "Actor.h"
#include "Engine.h"
#include "Scene.h"
#include "SubSceneActor.h"
#include "World.h"

namespace engine {

ObjectReference SceneActorProvider::FindActor(const ObjectPath& path)
{
    if (m_actor.GetAs<Actor>())
    {
        Pickable* object = FindObject(m_actor.GetAs<Actor>()->GetScene(), path);
        if (object && object->GetType() == BaseObject::Type_Actor)
            return object->GetHandle();
    }
    if (World* world = g_unkD870->GetWorld())
    {
        for (u32 i = 0; i < world->GetScenes().GetSize(); ++i)
        {
            Scene* scene = world->GetScenes()[i];
            if (scene)
            {
                Pickable* object = scene->FindObject(path.GetName());
                if (object)
                    return object->GetHandle();
            }
        }
    }
    if (Actor* actor = g_unkD870->FindActor(path.GetName()))
        return actor->GetHandle();
    return ObjectReference();
}

// Follows the path from the scene
Pickable* FindObject(Scene* scene, const ObjectPath& path)
{
    if (path.IsAbsolute())
        return NULL;
    Pickable* object = NULL;
    if (path.GetObject().GetHandle().IsValid())
    {
        object = static_cast<Pickable*>(path.GetObject().Get());
        if (object && object->GetType() == BaseObject::Type_Actor && object && object->GetScene() != scene)
            object = NULL;
    }
    if (!object)
    {
        u32 count = path.GetLevels().size();
        SubSceneActor* actor;
        for (u32 i = 0; scene && i < count; ++i)
        {
            const ObjectPath::Level& level = path.GetLevels()[i];
            if (level.m_isParent)
            {
                scene = scene->GetHolder() ? scene->GetHolder()->GetScene() : NULL;
            }
            else
            {
                u32 sceneCount = scene->GetSubScenes().size();
                bbool found = 0;
                for (u32 j = 0; j < sceneCount; ++j)
                {
                    actor = scene->GetSubScenes()[j];
                    String8 name = actor->GetDisplayName();
                    String8 wanted = level.m_name;
                    if (name == wanted || name.ToLower() == wanted.ToLower())
                    {
                        found = 1;
                        scene = actor->GetSubScene();
                        break;
                    }
                }
                if (!found)
                    scene = NULL;
            }
        }
        if (!scene)
            return NULL;
        object = scene->FindObject(path.GetName());
    }
    if (object)
    {
        Pickable* result = DynamicCast<Pickable>(object, Pickable::c_id);
        if (result)
        {
            path.SetObject(result->GetHandle());
            return result;
        }
        return NULL;
    }
    return NULL;
}

}  // namespace engine
