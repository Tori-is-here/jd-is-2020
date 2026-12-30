#include "LinkComponent.h"

#include "Actor.h"
#include "LinkManager.h"
#include "Serializer.h"

namespace engine {

inline void LinkComponent::Attribute::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        serializer.SerializeId(NULL, m_id);
        serializer.SerializeString(NULL, m_value);
        serializer.EndObject();
    }
}

void LinkComponent::Child::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void LinkComponent::Child::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeObjectPath(NULL, *this);
    SerializeVector(serializer, m_attributes, flags);
}

bbool LinkComponent::Child::GetAttribute(const StringId& id, f32& value) const
{
    bbool found = 0;
    const Attribute* attribute = FindIf(m_attributes.begin(), m_attributes.end(), Attribute::HasId(id));
    if (attribute != m_attributes.end())
    {
        value = attribute->m_value.ToF32();
        found = 1;
    }
    return found;
}

bbool LinkComponent::Child::GetAttribute(const StringId& id, u32& value) const
{
    bbool found = 0;
    const Attribute* attribute = FindIf(m_attributes.begin(), m_attributes.end(), Attribute::HasId(id));
    if (attribute != m_attributes.end())
    {
        value = attribute->m_value.ToU32();
        found = 1;
    }
    return found;
}

void LinkComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void LinkComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (!(flags & 0x1800))
    {
        if (serializer.BeginCondition(flags, Serializer::Condition_Data))
            SerializeVector(serializer, m_children, flags);
        serializer.EndCondition();
    }
    serializer.EndCondition();
}

LinkComponent::LinkComponent() {}

LinkComponent::~LinkComponent() {}

void LinkComponent::Activate() { AddLinks(); }

void LinkComponent::Deactivate() { RemoveLinks(); }

void LinkComponent::AddLinks()
{
    Singleton<LinkManager>::s_instance->Remove(m_actor->GetHandle());
    u32 count = m_children.size();
    for (u32 i = 0; i < count; ++i)
    {
        const Child& child = m_children[i];
        Pickable* object = child.IsAbsolute() ? Pickable::Find(&child) : m_actor->FindObject(&child);
        if (object)
            Singleton<LinkManager>::s_instance->Add(m_actor->GetHandle(), object->GetHandle());
    }
}

void LinkComponent::RemoveLinks()
{
    if (LinkManager* manager = Singleton<LinkManager>::s_instance)
        manager->Remove(m_actor->GetHandle());
}

void LinkComponent::Send(GameEvent* event, bbool onlyPlain)
{
    for (u32 i = 0; i < m_children.size(); ++i)
    {
        const Child& child = m_children[i];
        if (onlyPlain && child.HasAttributes())
            continue;
        Pickable* object = m_actor->FindObject(&child);
        if (object)
            object->OnEvent(event);
    }
}

const char* LinkComponent::Child::GetTypeName() { return NULL; }

void LinkComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void LinkComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_capturesEvents);
    serializer.BeginCondition(flags, Serializer::Condition_Unk200);
    serializer.EndCondition();
}

LinkComponent_Template::LinkComponent_Template() : m_capturesEvents(0) {}

}  // namespace engine
