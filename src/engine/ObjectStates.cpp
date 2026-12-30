#include "ObjectStates.h"

#include "Pickable.h"

namespace engine {

ObjectStates::ObjectStates() {}

ObjectStates::~ObjectStates()
{
    for (States::Iterator i = m_states.GetBegin(); i != m_states.GetEnd(); ++i)
        i->m_second.Delete();
    for (SingleStates::Iterator i = m_singleStates.GetBegin(); i != m_singleStates.GetEnd(); ++i)
        i->m_second.Delete();
}

void ObjectStates::Unk1C2CC8(Pickable* object)
{
    if (object->IsSaved())
    {
        u32 handle = object->GetHandle().GetValue();
        States::Iterator i = m_states.Find(handle);
        if (i == m_states.GetEnd())
            m_states[object->GetHandle().GetValue()].Clear();
    }
}

void ObjectStates::AddSingle(Pickable* object)
{
    u32 handle = object->GetHandle().GetValue();
    SingleStates::Iterator i = m_singleStates.Find(handle);
    if (i == m_singleStates.GetEnd())
        m_singleStates[object->GetHandle().GetValue()].Clear();
}

void ObjectStates::Unk1C3318(Pickable* object)
{
    if (object->IsSaved())
    {
        States::Iterator i = m_states.Find(object->GetHandle().GetValue());
        if (i != m_states.GetEnd())
        {
            i->m_second.Delete();
            m_states.erase(i);
        }
    }
}

void ObjectStates::RemoveSingle(Pickable* object)
{
    u32 handle = object->GetHandle().GetValue();
    SingleStates::Iterator i = m_singleStates.Find(handle);
    if (i != m_singleStates.GetEnd())
    {
        i->m_second.Delete();
        m_singleStates.erase(i);
    }
}

ObjectStates::State* ObjectStates::Find(const Pickable* object)
{
    States::Iterator i = m_states.Find(object->GetHandle().GetValue());
    if (i != m_states.GetEnd())
        return &i->m_second;
    return NULL;
}

ObjectStates::SingleState* ObjectStates::FindSingle(const Pickable* object)
{
    u32 handle = object->GetHandle().GetValue();
    SingleStates::Iterator i = m_singleStates.Find(handle);
    if (i != m_singleStates.GetEnd())
        return &i->m_second;
    return NULL;
}

bbool ObjectStates::Contains(const Pickable* object)
{
    return m_states.Find(object->GetHandle().GetValue()) != m_states.GetEnd();
}

bbool ObjectStates::ContainsSingle(const Pickable* object)
{
    u32 handle = object->GetHandle().GetValue();
    return m_singleStates.Find(handle) != m_singleStates.GetEnd();
}

}  // namespace engine
