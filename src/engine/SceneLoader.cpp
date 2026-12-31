#include "SceneLoader.h"

#include "Actor.h"
#include "Engine.h"
#include "File.h"
#include "Map.h"
#include "ObjectFactory.h"
#include "Scene.h"
#include "Serializer.h"
#include "SubSceneActor.h"
#include "World.h"

namespace engine {

// The scenes that have been read for the world. Scenes that are in it more
// than once are only read from the disc the first time
static Map<u32, Archive> s_archives;
static Path s_path;
static s32 s_sceneCount;

static bbool ReadScene(Path& path, Scene* scene)
{
    bbool isNew = 1;
    bbool isRead = 0;
    Map<u32, Archive>::Iterator i = s_archives.Find(path.GetId());
    if (i != s_archives.GetEnd())
    {
        BinarySerializer serializer;
        isNew = 0;
        serializer.Init(&i->m_second, 0, NULL);
        serializer.StartReading();
        scene->Serialize(serializer, 0x40);
        isRead = 1;
    }
    if (isNew)
    {
        if (GetFiles()->HasUnk4C())
        {
            Path resolved = GetFiles()->Resolve(path, 1);
            BaseFile* file = GetFileServer()->Open(resolved, FileMode_Read);
            if (file)
            {
                u32 size = file->GetSize();
                u8* data = new (MemoryId_CommandArgs) u8[size];
                isRead = file->Read(data, size);
                GetFileServer()->Close(file);
                if (isRead)
                {
                    Archive archive(data, size);
                    BinarySerializer serializer;
                    serializer.Init(&archive, 0, NULL);
                    scene->Serialize(serializer, 0x40);
                    delete data;
                }
            }
            else
            {
                String8 text;
                path.ToString(text);
            }
        }
        if (isRead)
            scene->SetPath(path);
    }
    return isRead;
}

static bbool LoadScene(Path& path, Scene* scene, SubSceneActor* holder)
{
    bbool isLoaded = 1;
    if (!path.IsDefault())
    {
        Path copy(path);
        isLoaded = ReadScene(copy, scene);
    }
    if (isLoaded)
    {
        u32 id = path.GetId();
        if (s_archives.Find(id) == s_archives.GetEnd())
        {
            s_archives.GetOnce(id) = Archive(0);
            BinarySerializer serializer;
            const u32& key = id;
            serializer.Init(&s_archives.Find(key)->m_second, 0, NULL);
            scene->Serialize(serializer, 0x80);
        }
        const Vector<Actor*>& actors = scene->GetActors();
        s32 count = actors.size();
        for (u32 i = 0; i < count; ++i)
        {
            Actor* object = actors[i];
            SubSceneActor* actor = DynamicCast<SubSceneActor>(object, SubSceneActor::c_id);
            if (actor)
            {
                Scene* subScene;
                if (actor->IsEmbedded())
                {
                    subScene = actor->GetSubScene();
                    subScene->SetPath(Path("", 0));
                    actor->SetPath(Path("", 0));
                }
                else
                    subScene = CreateScene(actor->GetPath(), scene->GetWorld());
                isLoaded &= LoadScene(actor->GetPath(), subScene, actor);
            }
        }
        if (holder)
            holder->SetSubScene(scene);
    }
    return isLoaded;
}

static bbool LoadScene(Path& path, Archive* data, Scene* scene)
{
    BinarySerializer serializer;
    bbool isLoaded = 1;
    serializer.Init(data, 0, NULL);
    serializer.StartReading();
    scene->Serialize(serializer, 0x40);
    scene->SetPath(path);
    u32 id = path.GetId();
    if (s_archives.Find(id) == s_archives.GetEnd())
    {
        s_archives.GetOnce(id) = Archive(0);
        const u32& key = id;
        serializer.Init(&s_archives.Find(key)->m_second, 0, NULL);
        scene->Serialize(serializer, 0x80);
    }
    const Vector<Actor*>& actors = scene->GetActors();
    s32 count = actors.size();
    for (u32 i = 0; i < count; ++i)
    {
        Actor* object = actors[i];
        if (!object)
            continue;
        SubSceneActor* actor = DynamicCast<SubSceneActor>(object, SubSceneActor::c_id);
        if (actor)
        {
            Scene* subScene;
            if (actor->IsEmbedded())
            {
                subScene = actor->GetSubScene();
                subScene->SetPath(Path("", 0));
                actor->SetPath(Path("", 0));
            }
            else
                subScene = CreateScene(actor->GetPath(), scene->GetWorld());
            isLoaded &= LoadScene(actor->GetPath(), subScene, actor);
        }
    }
    return isLoaded;
}

static bbool ReadActor(Actor* actor, const SpawnInfoReference& reference)
{
    SpawnInfo* info = reference.Get();
    BinarySerializer serializer;
    Serializer* used = NULL;
    Archive archive(0);
    bbool isRead = 0;
    {
        Path path = GetFiles()->Resolve(info->m_path, 1);
        BaseFile* file = GetFileServer()->Open(path, FileMode_Read);
        if (file)
        {
            u32 size = file->GetSize();
            archive.Init(size, size, 1);
            isRead = file->Read(archive.GetData(), size);
            archive.StartReading();
            GetFileServer()->Close(file);
            serializer.Init(&archive, 0, NULL);
            used = &serializer;
        }
    }
    if (isRead)
        actor->Serialize(*used, 0x40);
    return isRead;
}

void LoadWorld(WorldRequest* request)
{
    World* world = request->m_world;
    if (world)
    {
        s_archives.clear();
        Scene* scene = CreateScene(request->m_path, world);
        Path path(request->m_path);
        s_path = path;
        Path mounted = GetFileServer()->Unk20(path);
        scene->SetMounted(GetFileServer()->Mount(mounted, 0, 2, 0));
        if (request->m_data.GetSize() > 0)
            LoadScene(path, &request->m_data, scene);
        else
            LoadScene(path, scene, NULL);
        world->AddScene(scene);
        if (request->m_isLoaded)
            world->Load();
        Vector<Path>().swap(scene->GetUnkF4());
        s_archives.clear();
        s_path = Path::c_empty;
    }
}

Scene* CreateScene(const Path& path, World* world)
{
    String8 name;
    String8 base = path.GetNameWithoutExtension();
    name.SetFormat("%s_%d", base.CStr(), s_sceneCount++);
    Scene* scene = new (MemoryId_Scene) Scene;
    scene->SetName(name);
    scene->SetPath(path);
    scene->SetWorld(world);
    return scene;
}

bbool LoadActor(const SpawnInfoReference& reference)
{
    SpawnInfo* info = reference.Get();
    Actor* actor = info->m_actor;
    if (!actor)
        return 0;
    if (info->m_path.IsDefault() && info->m_data.GetSize() == 0)
        return 0;
    actor->LoadResources();
    static String8 s_template("tpl");
    static String8 s_actor("act");
    if (info->m_data.GetSize() != 0)
    {
        BinarySerializer serializer;
        serializer.Init(&reference->m_data, 0, NULL);
        actor->Serialize(serializer, 0x40);
    }
    else if (info->m_path.GetExtension() == s_template)
        actor->SetTemplatePath(reference->m_path);
    else if (info->m_path.GetExtension() == s_actor)
        ReadActor(actor, reference);
    else
        return 0;

    if (info->m_keepsDepth)
        actor->SetInitialPosition2(reinterpret_cast<const Vec2&>(info->m_position));
    else
    {
        Vec3 position = info->m_position;
        position.m_z += actor->GetInitialPosition().m_z;
        actor->SetInitialPosition(position);
    }
    actor->SetInitialAngle(info->m_angle);
    actor->SetInitialFlip(info->m_flip);
    actor->SetSaved(info->m_isSaved);
    if (!info->m_name.IsEmpty())
        actor->SetName(info->m_name);
    actor->SetBounds(Aabb(reinterpret_cast<const Vec2&>(info->m_position), reinterpret_cast<const Vec2&>(info->m_position)));
    if (!info->m_scenePath.IsDefault())
    {
        SubSceneActor* holder = DynamicCast<SubSceneActor>(actor, SubSceneActor::c_id);
        if (holder)
        {
            const Path& scenePath = info->m_scenePath;
            Scene* scene = CreateScene(scenePath, NULL);
            holder->SetPath(info->m_scenePath);
            LoadScene(info->m_scenePath, scene, holder);
            if (info->m_isLoaded)
                scene->Load();
        }
    }
    if (info->m_updateMode)
        actor->SetUnk8_21(info->m_updateMode);
    if (info->m_isLoaded)
        actor->Load(1);
    if (info->m_isDisabled)
        actor->Disable();
    void* object = info->m_parent.Get();
    Actor* parent = object ? static_cast<Actor*>(object) : NULL;
    if (parent)
        actor->Bind(0, parent, 0, u32(-1), 1, 2, 1, 0);
    return 1;
}

void DeleteWorld(World* world)
{
    if (world->IsLoaded())
        world->Unload();
    delete world;
    s_archives.clear();
}

void DeleteObject(Pickable* object)
{
    if (object->IsLoadStarted())
        object->Unload(0);
    delete object;
}

}  // namespace engine
