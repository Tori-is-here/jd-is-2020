#include "SoundCategories.h"

#include "Serializer.h"
#include "SoundInstance.h"

namespace engine {

static inline void DescribeValue(Serializer& serializer, u32 value)
{
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(value, NULL);
}

void SoundCategory_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SoundCategory_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_name);
    serializer.SerializeU32(NULL, m_count);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_mode));
    DescribeValue(serializer, SoundDescriptor_Template::UnkB4_Unk0);
    DescribeValue(serializer, SoundDescriptor_Template::UnkB4_Unk1);
    DescribeValue(serializer, SoundDescriptor_Template::UnkB4_Unk2);
    DescribeValue(serializer, SoundDescriptor_Template::UnkB4_Unk3);
    serializer.EndEnum();
}

void SoundCategory::Add(SoundInstance* x)
{
    if (m_count == m_instances.size())
    {
        SoundInstance* old = m_instances[0];
        if (m_mode == SoundDescriptor_Template::UnkB4_Unk2)
        {
            // The one that is heard the least
            for (Vector<SoundInstance*>::Iterator i = m_instances.begin() + 1; i != m_instances.end(); ++i)
            {
                if (old->GetLoudness() > (*i)->GetLoudness())
                    old = *i;
            }
        }
        old->Stop(0.2f);
        old->RemoveFromCategories();
    }
    m_instances.push_back(x);
    if (IsShared())
        ++m_userCount;
}

void SoundCategory::Remove(SoundInstance* x)
{
    s32 i = m_instances.FindIndex(x);
    if (IsShared() && m_userCount)
        --m_userCount;
    m_instances.RemoveAt(i);
}

SoundCategories::~SoundCategories()
{
    while (m_categories.size())
    {
        SoundCategory* category = m_categories[0];
        m_categories.SwapRemove(0);
        delete category;
    }
    while (m_actorCategories.size())
    {
        SoundCategory* category = m_actorCategories[0];
        m_actorCategories.SwapRemove(0);
        delete category;
    }
}

void SoundCategories::Init(const Vector<SoundCategory_Template>& categories)
{
    Vector<SoundCategory_Template>::Iterator i = categories.First();
    m_categories.Reserve(categories.size());
    for (; i != categories.Last(); ++i)
        m_categories.push_back(new (MemoryId_Sound) SoundCategory(ObjectReference::c_none, i->m_name, i->m_mode, i->m_count));
}

void SoundCategories::DeleteUnused()
{
    for (u32 i = 0; i < m_actorCategories.size(); ++i)
    {
        SoundCategory* category = m_actorCategories[i];
        if (!category->m_instances.size())
        {
            m_actorCategories.RemoveFast(i);
            delete category;
            --i;
        }
    }
}

bbool SoundCategories::Add(SoundInstance* x, ObjectReference actor, const SoundDescriptor_Template* descriptor)
{
    SoundCategory* category = NULL;
    SoundCategory* own = NULL;
    if (descriptor->m_unkB0 >= 0)
        category = m_categories[descriptor->m_unkB0];
    if (descriptor->m_unkB8 != u32(-1))
        own = Find(actor, descriptor->m_name);
    if (!own && descriptor->m_unkB8 != u32(-1))
    {
        own = new (MemoryId_Sound) SoundCategory(actor, descriptor->m_name, descriptor->m_unkB4, descriptor->m_unkB8);
        m_actorCategories.push_back(own);
    }
    if ((!category || category->CanAdd()) && (!own || own->CanAdd()))
    {
        if (category)
            category->Add(x);
        x->m_category = category;
        if (own)
            own->Add(x);
        x->m_actorCategory = own;
        return 1;
    }
    return 0;
}

SoundInstance* SoundCategories::Share(const SoundDescriptor_Template* descriptor)
{
    SoundCategory* category = NULL;
    if (descriptor->m_unkB0 >= 0)
        category = m_categories[descriptor->m_unkB0];
    if (!category)
        return NULL;
    if (category->m_instances.size() > 1)
        return NULL;
    if (category->IsShared())
        ++category->m_userCount;
    return category->m_instances[0];
}

s32 SoundCategories::Unshare(SoundInstance* x)
{
    if (!x)
        return 0;
    SoundCategory* category = x->m_category;
    if (category)
    {
        if (category->IsShared() && category->m_userCount)
            --category->m_userCount;
        return category->m_userCount;
    }
    return 0;
}

SoundCategory* SoundCategories::Find(ObjectReference actor, StringId name) const
{
    for (Vector<SoundCategory*>::Iterator i = m_actorCategories.First(); i != m_actorCategories.Last(); ++i)
    {
        const SoundCategory& category = **i;
        if (category.IsOf(actor, name))
            return *i;
    }
    return NULL;
}

s32 SoundCategories::Find(StringId name) const
{
    for (u32 i = 0; i < m_categories.size(); ++i)
    {
        if (m_categories[i]->m_name == name)
            return i;
    }
    return -1;
}

}  // namespace engine
