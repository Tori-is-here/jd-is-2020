#include "World.h"
#include "Actor.h"
#include "ActorBinding.h"
#include "Engine.h"
#include "Frise.h"
#include "SubSceneActor.h"

namespace engine {

World::World()
    : m_active(0), m_unk2C_1(0), m_unk2C_2(1), m_unk2C_3(1), m_unk2C_4(0), m_isStopping(0), m_flip(0), m_loaded(0),
      m_started(0), m_isHandleRemoved(0), m_position(Vec3::c_zero), m_angle(0.0f), m_scale(Vec2::c_one)
{
}

World::~World()
{
    delete GetFirstScene();
    if (m_isHandleRemoved)
        m_handle.Clear();
}

void World::Load()
{
    if (!m_loaded)
    {
        Scene* scene = GetFirstScene();
        if (scene)
            scene->Load();
        m_loaded = 1;
    }
    PrepareFrises();
}

void World::Start()
{
    if (!m_started)
    {
        Scene* scene = GetFirstScene();
        if (scene)
            scene->Start();
        m_started = 1;
    }
}

void World::Stop()
{
    if (m_started)
    {
        m_isStopping = 1;
        Scene* scene = GetFirstScene();
        if (scene)
            scene->Stop();
        m_started = 0;
    }
    if (!m_isHandleRemoved)
    {
        if (m_handle.IsValid())
            GetHandles()->Remove(Handle(m_handle));
        m_isHandleRemoved = 1;
    }
}

void World::Unload()
{
    if (m_loaded)
    {
        Scene* scene = GetFirstScene();
        if (scene)
        {
            scene->Unload();
            delete scene;
        }
        m_loaded = 0;
    }
}

void World::RemoveNow()
{
    if (GetFirstScene())
    {
        for (u32 i = 0; i < m_scenes.GetSize(); ++i)
            m_scenes[i]->RemoveNow(0, 1);
    }
}

// Only the conditions are left of these two
void World::Unk33AA44(f32 time)
{
    if (!m_unk2C_3)
        return;
    if (!m_unk2C_4)
        return;
}

void World::Unk33AA68()
{
    if (!m_unk2C_2)
        return;
    if (!m_unk2C_4)
        return;
}

void World::Reset(bbool reload)
{
    Scene* first = GetFirstScene();
    if (first)
    {
        Actor::SavedState state;
        bbool isActive = m_active;
        SetActive(0);
        first->RemoveNow(1, 1);
        first->RemoveUnsavedActors();
        u32 sceneCount = m_scenes.GetSize();
        m_savedActors.clear();
        m_savedFrises.clear();
        m_objects.clear();
        u32 mode = 1;
        if (reload)
            mode = 2;

        for (u32 i = 0; i < sceneCount; ++i)
        {
            Scene* scene = m_scenes[i];
            const Vector<Pickable*>& objects = scene->GetObjects();
            u32 count = objects.size();
            for (u32 j = 0; j < count; ++j)
            {
                Pickable* object = objects[j];
                if (object->GetClassId() == SubSceneActor::c_id)
                {
                    Actor* actor = static_cast<Actor*>(object);
                    if (actor->GetBinding() && !actor->GetParentReference().IsValid())
                        actor->BindToParent(mode);
                    actor->UpdateInParent();
                    actor->UpdateChildren();
                }
                else if (object->GetType() == Type_Frise)
                    m_savedFrises.push_back(static_cast<Frise*>(object));
                else if (object->GetType() == Type_Actor)
                {
                    Actor* actor = static_cast<Actor*>(object);
                    actor->SaveState(state, 1, 1);
                    actor->RestoreState(state, mode);
                    actor->Load(mode);
                    m_savedActors.push_back(state);
                }
                m_objects.push_back(object);
            }
        }

        u32 actor = 0;
        u32 frise = 0;
        u32 count = m_objects.size();
        for (u32 i = 0; i < count; ++i)
        {
            Pickable* object = m_objects[i];
            if (object->GetType() == Type_Actor)
            {
                if (object->GetClassId() != SubSceneActor::c_id)
                {
                    Pickable* saved = m_savedActors[actor].m_actor;
                    saved->Prepare(m_savedActors[actor++].m_enabled, mode);
                }
                else
                    object->Unk31824C();
            }
            else if (object->GetType() == Type_Frise)
                m_savedFrises[frise++]->Unk26F6E0();
            else
                object->Unk3182B0();
        }

        if (reload)
        {
            u32 actorCount = m_savedActors.size();
            for (u32 i = 0; i < actorCount; ++i)
                m_savedActors[i].m_actor->Reload();
            u32 friseCount = m_savedFrises.size();
            for (u32 i = 0; i < friseCount; ++i)
                m_savedFrises[i]->Unk26F754();
        }

        for (u32 i = 0; i < sceneCount; ++i)
        {
            SubSceneActor* holder = m_scenes[i]->GetHolder();
            if (holder)
                holder->UpdateBounds();
        }
        SetActive(isActive);
        m_savedActors.clear();
        m_objects.clear();
    }
}

bbool World::IsReady() const
{
    if (m_unk2C_4)
        return 0;
    return GetFirstScene()->IsReady();
}

Scene* World::GetFirstScene() const
{
    if (m_scenes.GetSize())
        return m_scenes[0];
    return NULL;
}

void World::AddScene(Scene* scene)
{
    scene->SetWorld(this);
    m_scenes.Add(scene);
    if (m_scenes.GetSize() == 1)
        m_name = scene->GetName();
    if (!scene->GetHolder())
    {
        if (m_loaded && !scene->IsLoaded())
        {
            scene->Load();
            if (m_started)
                scene->Start();
        }
        bbool isActive = m_active;
        if (isActive != scene->IsActive())
        {
            if (isActive)
                scene->Activate();
            else
            {
                scene->Unk3367C0();
                scene->Deactivate();
            }
        }
    }
}

void World::RemoveScene(Scene* scene)
{
    s32 index = m_scenes.Find(scene);
    if (index != -1)
    {
        m_scenes.EraseAt(index);
        scene->SetWorld(NULL);
    }
}

void World::SetActive(bbool x)
{
    if (m_active != x)
    {
        m_active = x;
        Scene* scene = GetFirstScene();
        if (x)
        {
            if (scene)
                scene->Activate();
            g_unkD870->OnWorldActivated(this);
        }
        else
        {
            if (scene)
            {
                scene->Unk3367C0();
                scene->Deactivate();
            }
            g_unkD870->OnWorldDeactivated(this);
        }
    }
}

void World::PrepareFrises()
{
    Scene* scene = GetFirstScene();
    if (scene)
    {
        Vector<Frise*> frises;
        scene->GetAllFrises(frises);
        Frise::Unk277F48(frises);
    }
}

// For the growing lists of saved actors
#pragma inline_depth(9)

// Nothing uses it
static SmallVector<World*, 1, 5> s_worlds;

}  // namespace engine
