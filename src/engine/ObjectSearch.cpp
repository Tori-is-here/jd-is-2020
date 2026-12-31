#include "Engine.h"
#include "FixedArray.h"
#include "ObjectPath.h"
#include "Pickable.h"
#include "Scene.h"
#include "SubSceneActor.h"
#include "World.h"
#include "WorldManager.h"

namespace engine {

// Finds objects with their paths, and the other way around

// The game doesn't call these two, but still has their texts. What they did is
// a guess
bbool IsSceneFile(const String8& name) { return name.Find(".isc", 0, NULL, 0) != NULL; }

bbool IsPlainInUrl(char x) { return strchr("$-_.+!*'(),/", x) != NULL; }

static String8 s_hexDigits("0123456789ABCDEF");

static BaseObject* GetFound(const ObjectPath* path)
{
    BaseObject* object = NULL;
    if (path->GetObject().IsValid())
        object = static_cast<BaseObject*>(path->GetObject().Get());
    return object;
}

// From one absolute path to the other
static bbool MakeRelative(ObjectPath* from, ObjectPath* to, ObjectPath* path)
{
    SubSceneActor* actor;
    path->ClearName();
    path->Clear();
    if (!from->IsAbsolute() || !to->IsAbsolute())
        return 0;

    u32 fromCount = from->GetLevels().size();
    u32 toCount = to->GetLevels().size();
    u32 i = 0;
    for (; i < fromCount && i < toCount; ++i)
    {
        const ObjectPath::Level& a = from->GetLevels()[i];
        const ObjectPath::Level& b = to->GetLevels()[i];
        if (a != b)
            break;
    }
    if (i == 0)
        return 0;

    Pickable* object = Pickable::Find(from);
    if (!object)
        return 0;
    Scene* scene = object->GetScene();
    if (!scene)
        return 0;

    ObjectPath::Level level;
    level.m_isParent = 1;
    for (u32 up = fromCount - 1; up >= i; --up)
    {
        SubSceneActor* holder = scene->GetHolder();
        if (!holder)
            return 0;
        scene = holder->GetScene();
        path->AddLevel(level);
    }

    level.m_isParent = 0;
    for (; i < toCount; ++i)
    {
        const ObjectPath::Level& next = to->GetLevels()[i];
        u32 count = scene->GetSubScenes().size();
        bbool found = 0;
        for (u32 j = 0; j < count; ++j)
        {
            actor = scene->GetSubScenes()[j];
            if (actor->GetName() == next.m_name)
            {
                found = 1;
                scene = actor->GetSubScene();
                break;
            }
        }
        if (!found || !scene)
            return 0;
        level.m_name = next.m_name;
        path->AddLevel(level);
    }
    path->SetName(to->GetName());
    path->SetObject(to->GetObject());
    path->SetAbsolute(0);
    return 1;
}

void Pickable::FindName(Pickable* object, ObjectPath* path)
{
    FixedArray<Scene*, 50> scenes;
    path->Clear();
    Scene* scene = object->GetScene();
    ObjectPath::Level level;
    while (scene)
    {
        scenes.Add(scene);
        SubSceneActor* holder = scene->GetHolder();
        scene = holder ? holder->GetScene() : NULL;
    }

    String8 text;
    for (s32 i = scenes.GetSize() - 1; i >= 0; --i)
    {
        SubSceneActor* holder = scenes[i]->GetHolder();
        if (holder)
            level.m_name = holder->GetName();
        else
        {
            scenes[i]->GetPath().ToString(text);
            level.m_name = text;
        }
        path->AddLevel(level);
    }
    path->SetName(object->GetName().CStr());
    path->SetObject(object->GetHandle());
    path->SetAbsolute(1);
}

bbool Pickable::MakePath(Pickable* from, Pickable* to, ObjectPath* path)
{
    if (!from->GetScene())
        return 0;
    if (!to->GetScene())
        return 0;
    if (from->GetScene()->GetWorld() != to->GetScene()->GetWorld())
        return 0;
    ObjectPath fromPath;
    ObjectPath toPath;
    FindName(from, &fromPath);
    FindName(to, &toPath);
    return MakeRelative(&fromPath, &toPath, path);
}

static Scene* FindScene(const ObjectPath* path);

Pickable* Pickable::Find(const ObjectPath* path)
{
    if (!path->IsAbsolute())
        return NULL;
    BaseObject* object = GetFound(path);
    if (!object)
    {
        Scene* scene = FindScene(path);
        if (!scene)
            return NULL;
        object = scene->FindObject(path->GetName());
    }
    if (object)
    {
        Pickable* pickable = DynamicCast<Pickable>(object, Pickable::c_id);
        if (pickable)
        {
            path->SetObject(pickable->GetHandle());
            return pickable;
        }
        return NULL;
    }
    return NULL;
}

// The path starts in the scene
static Pickable* FindInScene(Scene* scene, const ObjectPath* path)
{
    if (path->IsAbsolute())
        return NULL;
    BaseObject* object = NULL;
    if (path->GetObject().IsValid())
    {
        object = static_cast<BaseObject*>(path->GetObject().Get());
        Pickable* pickable = DynamicCast<Pickable>(object, Pickable::c_id);
        if (pickable && pickable->GetScene() != scene)
            object = NULL;
    }
    if (!object)
    {
        u32 levelCount = path->GetLevels().size();
        SubSceneActor* actor;
        for (u32 i = 0; scene && i < levelCount; ++i)
        {
            const ObjectPath::Level& level = path->GetLevels()[i];
            if (level.m_isParent)
            {
                SubSceneActor* holder = scene->GetHolder();
                scene = holder ? holder->GetScene() : NULL;
            }
            else
            {
                u32 count = scene->GetSubScenes().size();
                bbool found = 0;
                for (u32 j = 0; j < count; ++j)
                {
                    actor = scene->GetSubScenes()[j];
                    if (actor->GetName() == level.m_name)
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
        object = scene->FindObject(path->GetName());
    }
    if (object)
    {
        Pickable* pickable = DynamicCast<Pickable>(object, Pickable::c_id);
        if (pickable)
        {
            path->SetObject(pickable->GetHandle());
            return pickable;
        }
        return NULL;
    }
    return NULL;
}

Pickable* Pickable::FindObject(const ObjectPath* path) { return FindInScene(m_scene, path); }

// The scene of an absolute path
static Scene* FindScene(const ObjectPath* path)
{
    if (!path->IsAbsolute())
        return NULL;
    u32 levelCount = path->GetLevels().size();
    if (levelCount == 0)
        return NULL;

    Scene* scene = NULL;
    u32 worldCount = GetWorldManager()->GetWorlds().GetSize();
    const ObjectPath::Level& root = path->GetLevels()[0];
    String8 text;
    for (u32 i = 0; i < worldCount; ++i)
    {
        Scene* first = GetWorldManager()->GetWorlds()[i]->GetFirstScene();
        if (first)
        {
            first->GetPath().ToString(text);
            bbool isSame;
            {
                String8 x(text);
                String8 y(root.m_name);
                isSame = x.ToLower() == y.ToLower();
            }
            if (isSame)
            {
                scene = first;
                break;
            }
        }
    }
    if (!scene)
        return NULL;

    for (u32 i = 1; scene && i < levelCount; ++i)
    {
        SubSceneActor* actor;
        const ObjectPath::Level& level = path->GetLevels()[i];
        u32 count = scene->GetSubScenes().size();
        bbool found = 0;
        for (u32 j = 0; j < count; ++j)
        {
            actor = scene->GetSubScenes()[j];
            bbool isSame;
            {
                String8 x(actor->GetName());
                String8 y(level.m_name);
                isSame = x.ToLower() == y.ToLower();
            }
            if (isSame)
            {
                found = 1;
                scene = actor->GetSubScene();
                break;
            }
        }
        if (!found)
        {
            scene = NULL;
            break;
        }
    }
    return scene;
}

}  // namespace engine
