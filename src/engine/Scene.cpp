#include "Scene.h"

#include "Actor.h"
#include "Engine.h"
#include "Frise.h"
#include "MetaFrieze.h"
#include "ObjectStates.h"
#include "PathVector.h"
#include "Serializer.h"
#include "SubSceneActor.h"
#include "World.h"
#include "WorldManager.h"

#include <math.h>

namespace engine {

u32 GetDataVersion();
u32 GetPlatform(const String8& text);

template <class T>
static inline bbool Contains(const Vector<T>& elements, const T& x)
{
    return Find(elements.begin(), elements.end(), x) != elements.end();
}

void Scene::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Scene::SerializeMembers(Serializer& serializer, u32 flags)
{
    if ((flags & 0x80) && !(serializer.m_flags & Serializer::Flag_Unk4))
        BeginSave();

    u32 version = GetDataVersion();
    if (serializer.BeginCondition(flags, 0x80))
        serializer.SerializeU32(NULL, version);
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, 0x40))
        serializer.SerializeU32(NULL, m_unkE4);
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
        SerializePaths(serializer, m_unkF4);
    serializer.EndCondition();
    SerializePointers(serializer, m_frises, flags);
    SerializePointers(serializer, m_metaFriezes, flags);
    SerializeObjects(serializer, m_actors, &g_engine.m_actorFactory->m_factory, flags);
    SerializeVector(serializer, m_links, flags);
    SerializeMember(serializer, m_configs, flags);

    if ((flags & 0x80) && !(serializer.m_flags & Serializer::Flag_Unk4))
        EndSave();
    if ((flags & 0x40) && !(serializer.m_flags & Serializer::Flag_Unk4))
        RegisterObjects();
    serializer.SerializeS32(NULL, m_viewFamily);
}

Scene::Scene()
    : m_loaded(0), m_active(0), m_started(0), m_isHandleRemoved(0), m_isMounted(0), m_world(NULL), m_holder(NULL),
      m_unkE4(0), m_renderWorld(NULL), m_viewFamily(0)
{
}

Scene::~Scene()
{
    for (u32 i = 0; i < m_actors.size(); ++i)
    {
        delete m_actors[i];
        m_actors[i] = NULL;
    }
    for (u32 i = 0; i < m_frises.size(); ++i)
    {
        delete m_frises[i];
        m_frises[i] = NULL;
    }
    for (u32 i = 0; i < m_metaFriezes.size(); ++i)
    {
        delete m_metaFriezes[i];
        m_metaFriezes[i] = NULL;
    }
    if (m_isHandleRemoved)
        m_handle.Clear();
}

void Scene::BeginSave()
{
    HideUnsaved();
    for (u32 i = 0; i < m_objects.size(); ++i)
    {
        Pickable* object = m_objects[i];
        Vec2 scale = object->GetInitialScale();
        scale.m_x = fabsf(scale.m_x);
        scale.m_y = fabsf(scale.m_y);
        object->SetInitialScale(scale);
    }
}

void Scene::EndSave() { ShowUnsaved(); }

void Scene::RegisterObjects()
{
    for (u32 i = 0; i < m_actors.size(); ++i)
        GetWorldManager()->Register(m_actors[i]);
    for (u32 i = 0; i < m_frises.size(); ++i)
        GetWorldManager()->Register(m_frises[i]);
}

void Scene::Load()
{
    if (m_loaded)
        return;

    for (Vector<Frise*>::Iterator i = m_frises.begin(); i != m_frises.end();)
    {
        Frise* frise = *i;
        if (!frise)
        {
            *i = m_frises[m_frises.size() - 1];
            m_frises.pop_back();
        }
        else
        {
            g_engine.m_states->AddSingle(frise);
            m_objects.push_back(frise);
            ++i;
        }
    }
    for (Vector<Actor*>::Iterator i = m_actors.begin(); i != m_actors.end();)
    {
        Actor* actor = *i;
        if (!actor)
        {
            *i = m_actors[m_actors.size() - 1];
            m_actors.pop_back();
        }
        else
        {
            ++i;
            m_objects.push_back(actor);
            SubSceneActor* subScene = DynamicCast<SubSceneActor>(actor, SubSceneActor::c_id);
            if (subScene)
                m_subScenes.push_back(subScene);
        }
    }

    for (u32 i = 0; i < m_objects.size(); ++i)
    {
        Pickable* object = m_objects[i];
        object->LoadResources();
        object->SetScene(this);
        object->Load(1);
    }
    for (Vector<Actor*>::Iterator i = m_actors.begin(); i != m_actors.end(); ++i)
    {
        Actor* actor = *i;
        if (!DynamicCast<SubSceneActor>(actor, SubSceneActor::c_id))
            g_engine.m_states->Unk1C2CC8(actor);
    }
    RemoveNow(0, 0);
    UpdateViewFamily();
    m_loaded = 1;
}

void Scene::Start()
{
    if (!m_started)
    {
        for (u32 i = 0; i < m_objects.size(); ++i)
            m_objects[i]->Start(0);
        m_started = 1;
    }
    if (!(g_engine.m_config->m_filterPlatform == String8("")))
    {
        for (u32 i = 0; i < m_objects.size(); ++i)
        {
            Pickable* object = m_objects[i];
            if (IsFiltered(object->GetName(), PlatformId(GetPlatform(g_engine.m_config->m_filterPlatform))))
                Remove(object, 1);
        }
    }
}

void Scene::Stop()
{
    RemoveNow(0, 1);
    for (u32 i = 0; i < m_objects.size(); ++i)
        m_objects[i]->Stop(0);
    RemoveNow(0, 1);
    if (!m_isHandleRemoved)
    {
        if (m_handle.IsValid())
            GetHandles()->Remove(Handle(m_handle));
        m_isHandleRemoved = 1;
    }
}

void Scene::Unload()
{
    RemoveAll();
    World* world = m_world;
    if (world)
    {
        GetWorldManager()->RemoveScene(this);
        world->RemoveScene(this);
    }
    if (!m_path.IsDefault() && m_isMounted)
    {
        Path path = GetFileServer()->Unk20(m_path);
        GetFileServer()->Unmount(path);
    }
}

bbool Scene::IsRemoving(const Pickable* object) { return object->IsRemoving(); }

bbool Scene::IsReady() const
{
    bbool result = 1;
    for (u32 i = 0; i < m_objects.size(); ++i)
    {
        const Pickable* object = m_objects[i];
        if (!object->IsRemoving() && !object->IsLoaded())
        {
            result = 0;
            break;
        }
    }
    u32 count = m_subScenes.size();
    for (u32 i = 0; i < count; ++i)
    {
        const SubSceneActor* actor = m_subScenes[i];
        if (!actor->IsRemoving())
        {
            const Scene* scene = actor->GetSubScene();
            if (scene && !scene->IsReady())
            {
                result = 0;
                break;
            }
        }
    }
    return result;
}

void Scene::Add(Pickable* object)
{
    switch (object->GetType())
    {
    case Type_Actor:
    {
        SubSceneActor* subScene = DynamicCast<SubSceneActor>(object, SubSceneActor::c_id);
        if (subScene)
            m_subScenes.push_back(subScene);
        else
            g_engine.m_states->Unk1C2CC8(object);
        m_actors.push_back(static_cast<Actor*>(object));
        break;
    }
    case Type_Frise:
        m_frises.push_back(static_cast<Frise*>(object));
        g_engine.m_states->AddSingle(object);
        break;
    case Type_MetaFrieze:
        m_metaFriezes.push_back(static_cast<MetaFrieze*>(object));
        break;
    }
    object->SetInRemovals(0);
    m_objects.push_back(object);
    GetWorldManager()->Register(object);
    object->SetScene(this);
    if (m_loaded && !object->IsLoadStarted())
        object->Load(1);
    if (m_started && !object->IsStarted())
        object->Start(0);
    if (m_world && m_world->IsActive())
        object->Activate();
}

void Scene::Remove(Pickable* object, bbool isDeleted)
{
    switch (object->GetType())
    {
    case Type_Actor:
        RemoveActor(static_cast<Actor*>(object), isDeleted);
        break;
    case Type_Frise:
        RemoveFrise(static_cast<Frise*>(object), isDeleted);
        break;
    case Type_MetaFrieze:
        RemoveMetaFrieze(static_cast<MetaFrieze*>(object), isDeleted);
        break;
    }
}

void Scene::RemoveFrise(Frise* object, bbool isDeleted)
{
    if (object->IsInRemovals())
    {
        for (u32 i = 0; i < m_removedFrises.GetSize(); ++i)
        {
            if (m_removedFrises[i].m_object == object)
            {
                m_removedFrises[i].m_isDeleted |= isDeleted;
                break;
            }
        }
    }
    else
    {
        if (g_engine.m_states->ContainsSingle(object))
            g_engine.m_states->RemoveSingle(object);
        object->SetInRemovals(1);
        m_removedFrises.Add(Removal(object, isDeleted));
    }
}

void Scene::RemoveMetaFrieze(MetaFrieze* object, bbool isDeleted)
{
    if (object->IsInRemovals())
    {
        for (u32 i = 0; i < m_removedMetaFriezes.GetSize(); ++i)
        {
            if (m_removedMetaFriezes[i].m_object == object)
            {
                m_removedMetaFriezes[i].m_isDeleted |= isDeleted;
                break;
            }
        }
    }
    else
    {
        object->SetInRemovals(1);
        m_removedMetaFriezes.Add(Removal(object, isDeleted));
    }
}

void Scene::RemoveActor(Actor* object, bbool isDeleted)
{
    if (object->IsInRemovals())
    {
        for (u32 i = 0; i < m_removedActors.GetSize(); ++i)
        {
            if (m_removedActors[i].m_object == object)
            {
                m_removedActors[i].m_isDeleted |= isDeleted;
                break;
            }
        }
    }
    else
    {
        SubSceneActor* subScene = DynamicCast<SubSceneActor>(object, SubSceneActor::c_id);
        if (!subScene)
        {
            if (g_engine.m_states->Contains(object))
                g_engine.m_states->Unk1C3318(object);
        }
        object->SetInRemovals(1);
        m_removedActors.Add(Removal(object, isDeleted));
    }
}

void Scene::RemoveNow(bbool subScenes, bbool later)
{
    while (m_removedActors.GetSize() || m_removedFrises.GetSize() || m_removedMetaFriezes.GetSize())
        ProcessRemovals(later);
    if (subScenes)
    {
        u32 count = m_subScenes.size();
        for (u32 i = 0; i < count; ++i)
        {
            SubSceneActor* actor = m_subScenes[i];
            Scene* scene = actor->GetSubScene();
            if (scene)
                scene->RemoveNow(1, later);
        }
    }
}

void Scene::ProcessRemovals(bbool later)
{
    Vector<Pickable*> deleted;
    deleted.Reserve(0x100);
    while (m_removedFrises.GetSize() || m_removedActors.GetSize() || m_removedMetaFriezes.GetSize())
    {
        deleted.clear();
        for (u32 i = 0; i < m_removedFrises.GetSize(); ++i)
        {
            Pickable* const object = m_removedFrises[i].m_object;
            if (object->GetScene() == this && m_active)
                object->Deactivate();
            s32 index = m_frises.FindIndex(static_cast<Frise*>(object));
            if (index >= 0)
            {
                m_frises.SwapRemove(index);
                GetWorldManager()->Unregister(object);
                if (m_removedFrises[i].m_isDeleted)
                    deleted.push_back(object);
                else
                    object->SetScene(NULL);
                m_objects.Remove(object);
            }
            object->SetInRemovals(0);
        }
        m_removedFrises.Clear();
        for (u32 i = 0; i < m_removedMetaFriezes.GetSize(); ++i)
        {
            Pickable* const object = m_removedMetaFriezes[i].m_object;
            if (object->GetScene() == this && m_active)
                object->Deactivate();
            s32 index = m_metaFriezes.FindIndex(static_cast<MetaFrieze*>(object));
            if (index >= 0)
            {
                m_metaFriezes.SwapRemove(index);
                if (m_removedMetaFriezes[i].m_isDeleted)
                    deleted.push_back(object);
                else
                    object->SetScene(NULL);
                m_objects.Remove(object);
            }
            object->SetInRemovals(0);
        }
        m_removedMetaFriezes.Clear();
        for (u32 i = 0; i < m_removedActors.GetSize(); ++i)
        {
            Pickable* const object = m_removedActors[i].m_object;
            if (object->GetScene() == this && m_active)
                object->Deactivate();
            s32 index = m_actors.FindIndex(static_cast<Actor*>(object));
            if (index >= 0)
            {
                SubSceneActor* subScene = DynamicCast<SubSceneActor>(static_cast<Actor*>(object), SubSceneActor::c_id);
                if (subScene)
                {
                    s32 subSceneIndex = m_subScenes.FindIndex(subScene);
                    if (subSceneIndex >= 0)
                        m_subScenes.SwapRemove(subSceneIndex);
                }
                m_actors.RemoveAt(index);
                GetWorldManager()->Unregister(object);
                if (m_removedActors[i].m_isDeleted)
                    deleted.push_back(object);
                else
                    object->SetScene(NULL);
                m_objects.Remove(object);
                object->SetInRemovals(0);
            }
        }
        m_removedActors.Clear();

        for (u32 i = 0; i < deleted.size(); ++i)
        {
            Pickable* object = deleted[i];
            if (later)
                GetWorldManager()->Remove(object, 1);
            else
            {
                object->SetScene(NULL);
                if (object->IsStarted())
                    object->Stop(0);
                object->Unload(0);
                delete object;
            }
        }
    }
}

void Scene::Activate()
{
    m_active = 1;
    u32 count = m_objects.size();
    for (u32 i = 0; i < count; ++i)
        m_objects[i]->Activate();
}

void Scene::Unk3367C0()
{
    if (m_active)
    {
        u32 subScenes = m_subScenes.size();
        for (u32 i = 0; i < subScenes; ++i)
        {
            Scene* scene = m_subScenes[i]->GetSubScene();
            if (scene)
                scene->Unk3367C0();
        }
        u32 count = m_objects.size();
        for (u32 i = 0; i < count; ++i)
        {
            Pickable* object = m_objects[i];
            if (object->IsUnk8_8())
                object->Unk64();
        }
    }
}

void Scene::Deactivate()
{
    u32 count = m_objects.size();
    for (u32 i = 0; i < count; ++i)
    {
        Pickable* object = m_objects[i];
        if (object->IsUnk8_8())
            object->Unk64();
    }
    for (u32 i = 0; i < count; ++i)
        m_objects[i]->Deactivate();
    m_active = 0;
}

void Scene::RemoveAll()
{
    RemoveNow(0, 0);
    for (u32 i = 0; i < m_actors.size(); ++i)
    {
        Remove(m_actors[i], 1);
        m_actors[i]->Unk3185A8();
    }
    for (u32 i = 0; i < m_frises.size(); ++i)
    {
        Remove(m_frises[i], 1);
        m_frises[i]->Unk3185A8();
    }
    for (u32 i = 0; i < m_metaFriezes.size(); ++i)
    {
        Remove(m_metaFriezes[i], 1);
        m_metaFriezes[i]->Unk3185A8();
    }
    RemoveNow(0, 0);
    m_filters.clear();
    m_loaded = 0;
    m_started = 0;
}

void Scene::Unk3370B4()
{
    for (u32 i = 0; i < m_actors.size(); ++i)
    {
        Actor* actor = m_actors[i];
        if (actor)
        {
            if (!DynamicCast<SubSceneActor>(actor, SubSceneActor::c_id))
                actor->Unk14D61C();
        }
    }
    for (u32 i = 0; i < m_subScenes.size(); ++i)
    {
        Scene* scene = m_subScenes[i]->GetSubScene();
        if (scene)
            scene->Unk3370B4();
    }
}

Pickable* Scene::FindObject(const String8& name) const
{
    for (u32 i = 0; i < m_objects.size(); ++i)
    {
        Pickable* object = m_objects[i];
        if (!object->GetName().IsEmpty() && object->GetName().Equals(name, 1))
            return object;
    }
    if (m_objects.size() == 0)
    {
        for (u32 i = 0; i < m_actors.size(); ++i)
        {
            Actor* actor = m_actors[i];
            if (!actor->GetName().IsEmpty() && actor->GetName().Equals(name, 1))
                return actor;
        }
        for (u32 i = 0; i < m_frises.size(); ++i)
        {
            Frise* frise = m_frises[i];
            if (!frise->GetName().IsEmpty() && frise->GetName().Equals(name, 1))
                return frise;
        }
    }
    return NULL;
}

void Scene::HideUnsaved()
{
    s32 count = m_actors.size();
    for (s32 i = 0; i < count; ++i)
    {
        Actor* actor = DynamicCast<Actor>(m_actors[i], Actor::c_id);
        if (actor)
        {
            if (actor->GetTemplatePath().IsDefault() || !actor->IsSaved() || actor->IsRemoving())
            {
                m_unsavedActors.push_back(actor);
                m_actors.SwapRemove(i);
                --count;
                --i;
            }
        }
    }
    count = m_frises.size();
    for (s32 i = 0; i < count; ++i)
    {
        Frise* frise = DynamicCast<Frise>(m_frises[i], Frise::c_id);
        if (frise)
        {
            if (frise->GetTemplatePath().IsDefault() || !frise->IsSaved() || frise->IsRemoving())
            {
                m_unsavedFrises.push_back(frise);
                m_frises.SwapRemove(i);
                --count;
                --i;
            }
        }
    }

    for (u32 i = 0; i < m_objects.size(); ++i)
    {
        for (Vector<TargetFilterList>::Iterator filter = m_filters.begin(); filter != m_filters.end();)
        {
            for (Vector<String8>::Iterator name = filter->m_objects.begin(); name != filter->m_objects.end();)
            {
                if (!FindObject(*name))
                    filter->m_objects.erase(name);
                else
                    ++name;
            }
            if (filter->m_objects.size() == 0)
                m_filters.Erase(filter, 1);
            else
                ++filter;
        }
    }
}

void Scene::ShowUnsaved()
{
    u32 frises = m_unsavedFrises.size();
    for (u32 i = 0; i < frises; ++i)
        m_frises.push_back(m_unsavedFrises[i]);
    m_unsavedFrises.clear();
    u32 actors = m_unsavedActors.size();
    for (u32 i = 0; i < actors; ++i)
        m_actors.push_back(m_unsavedActors[i]);
    m_unsavedActors.clear();
}

void Scene::RemoveUnsavedActors()
{
    u32 count = m_subScenes.size();
    for (u32 i = 0; i < count; ++i)
        m_subScenes[i]->RemoveUnsavedActors();
    for (u32 i = 0; i < m_actors.size(); ++i)
    {
        Actor* actor = m_actors[i];
        if (!actor->IsSaved())
            actor->Remove();
    }
    ProcessRemovals(1);
}

bbool Scene::IsFiltered(const String8& name, const PlatformId& platform)
{
    bbool result = 0;
    TargetFilterList key;
    key.m_platform = platform;
    Vector<TargetFilterList>::Iterator filter = Find(m_filters.begin(), m_filters.end(), key);
    if (filter != m_filters.end())
        result = Contains(filter->m_objects, name);
    return result;
}

void Scene::GetFrises(Vector<Frise*>& frises) const
{
    if (m_frises.size())
        frises.insert(frises.end(), m_frises.First(), m_frises.Last());
}

void Scene::GetAllFrises(Vector<Frise*>& frises) const
{
    GetFrises(frises);
    s32 count = m_actors.size();
    for (u32 i = 0; i < count; ++i)
    {
        SubSceneActor* actor = DynamicCast<SubSceneActor>(m_actors[i], SubSceneActor::c_id);
        if (actor)
        {
            Scene* scene = actor->GetSubScene();
            if (scene)
                scene->GetAllFrises(frises);
        }
    }
}

void Scene::UpdateViewFamily()
{
    for (Vector<Actor*>::Iterator i = m_actors.begin(); i != m_actors.end(); ++i)
    {
        if (*i)
        {
            SubSceneActor* subScene = DynamicCast<SubSceneActor>(*i, SubSceneActor::c_id);
            if (subScene)
            {
                if (subScene->GetSubScene())
                {
                    subScene->GetSubScene()->SetViewFamily(m_viewFamily);
                    subScene->GetSubScene()->UpdateViewFamily();
                }
            }
            else
            {
                Cell* cell = (*i)->GetCell();
                if (cell)
                    cell->SetUnk8(m_viewFamily);
            }
        }
    }
}

}  // namespace engine
