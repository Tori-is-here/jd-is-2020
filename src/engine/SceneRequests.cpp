#include "SceneRequests.h"

#include "Pickable.h"

namespace engine {

SceneRequests::SceneRequests() : m_hasRequests(0) {}

SceneRequests::~SceneRequests() {}

void SceneRequests::AddWorld(const WorldRequest& x)
{
    m_worlds.push_back(x);
    m_hasRequests = 1;
}

void SceneRequests::RemoveWorld(World* x)
{
    if (m_removedWorlds.FindIndex(x) == -1)
    {
        m_removedWorlds.push_back(x);
        m_hasRequests = 1;
    }
}

void SceneRequests::AddActor(const SpawnInfoReference& x)
{
    m_actors.push_back(x);
    m_hasRequests = 1;
}

void SceneRequests::RemoveObject(Pickable* x)
{
    if (!x->IsUnk8_14())
    {
        x->SetUnk8_14();
        m_removedObjects.push_back(x);
        m_hasRequests = 1;
    }
}

// Also gives the memory back
void SceneRequests::Clear()
{
    {
        Vector<WorldRequest> empty;
        m_worlds.swap(empty);
    }
    {
        Vector<World*> empty;
        m_removedWorlds.swap(empty);
    }
    {
        Vector<SpawnInfoReference> empty;
        m_actors.swap(empty);
    }
    {
        Vector<Pickable*> empty;
        m_removedObjects.swap(empty);
    }
    {
        Vector<LoadTask*> empty;
        m_tasks.swap(empty);
    }
    m_hasRequests = 0;
}

SceneRequests& SceneRequests::operator+=(const SceneRequests& x)
{
    bbool isAdded = 0;
    u32 count = x.m_worlds.size();
    m_worlds.Reserve(count + m_worlds.size());
    for (u32 i = 0; i < count; ++i)
    {
        isAdded = 1;
        m_worlds.push_back(x.m_worlds[i]);
    }
    count = x.m_removedWorlds.size();
    m_removedWorlds.Reserve(count + m_removedWorlds.size());
    for (u32 i = 0; i < count; ++i)
    {
        isAdded = 1;
        m_removedWorlds.push_back(x.m_removedWorlds[i]);
    }
    count = x.m_actors.size();
    m_actors.Reserve(count + m_actors.size());
    for (u32 i = 0; i < count; ++i)
    {
        isAdded = 1;
        m_actors.push_back(x.m_actors[i]);
    }
    count = x.m_removedObjects.size();
    m_removedObjects.Reserve(count + m_removedObjects.size());
    for (u32 i = 0; i < count; ++i)
    {
        isAdded = 1;
        m_removedObjects.push_back(x.m_removedObjects[i]);
    }
    count = x.m_tasks.size();
    m_tasks.Reserve(count + m_tasks.size());
    for (u32 i = 0; i < count; ++i)
    {
        isAdded = 1;
        m_tasks.push_back(x.m_tasks[i]);
    }
    if (isAdded)
        m_hasRequests = 1;
    return *this;
}

SceneRequests& SceneRequests::Take(SceneRequests& x)
{
    Clear();
    m_worlds.swap(x.m_worlds);
    m_removedWorlds.swap(x.m_removedWorlds);
    m_actors.swap(x.m_actors);
    m_removedObjects.swap(x.m_removedObjects);
    m_tasks.swap(x.m_tasks);
    m_hasRequests = x.m_hasRequests;
    return *this;
}

static inline void AtomicIncrement(s32* x)
{
    register s32* p = x;
    register s32 value;
    asm
    {
    retry:
        lwarx value, 0, p
        addi value, value, 1
        stwcx. value, 0, p
        bne- retry
    }
}

static inline s32 AtomicDecrement(s32* x)
{
    register s32* p = x;
    register s32 value;
    asm
    {
    retry:
        lwarx value, 0, p
        subi value, value, 1
        stwcx. value, 0, p
        bne- retry
    }
    return value;
}

SpawnInfoReference SpawnInfoReference::Create() { return SpawnInfoReference(new (MemoryId_SpawnInfo) SpawnInfo); }

SpawnInfoReference::SpawnInfoReference(const SpawnInfoReference& x) : m_info(x.m_info)
{
    AtomicIncrement(&m_info->m_referenceCount);
}

SpawnInfoReference::SpawnInfoReference(SpawnInfo* info) : m_info(info)
{
    AtomicIncrement(&info->m_referenceCount);
}

SpawnInfoReference::~SpawnInfoReference()
{
    SpawnInfo*& info = m_info;
    if (AtomicDecrement(&info->m_referenceCount) == 0)
    {
        delete info;
        info = NULL;
    }
}

}  // namespace engine
