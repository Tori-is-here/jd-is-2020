#include "Actor.h"
#include "Engine.h"
#include "Frise.h"
#include "MetaFrieze.h"
#include "ObjectFactory.h"
#include "PolyLine.h"
#include "Scene.h"
#include "SubSceneActor.h"

namespace engine {

template <class T>
inline bbool IsClass(u32 id) { return T::IsClassId(id); }

template <class T>
inline void* CreateAt(void* memory) { return new (memory) T; }

template <class T>
inline void AddClass(ObjectFactory& factory)
{
    factory.Add(T::c_id, &CreateObject<T>, &CreateAt<T>, &IsClass<T>, 4, sizeof(T), 0);
}

// SubSceneActors don't come from the pool of the actors
template <>
inline void* CreateObject<SubSceneActor>() { return ::new (MemoryId_Serializer) SubSceneActor; }

PickableFactory::PickableFactory() : m_factory("BaseObject")
{
    AddClass<Scene>(m_factory);
    AddClass<Actor>(m_factory);
    AddClass<SubSceneActor>(m_factory);
    AddClass<Frise>(m_factory);
    AddClass<PolyLine>(m_factory);
    AddClass<MetaFrieze>(m_factory);
}

}  // namespace engine
