// The game was made with a limit on how deep functions are inlined
#pragma inline_depth(5)

#include "ObjectFactory.h"

namespace engine {

static Vector<ObjectFactory*> s_factories;

ObjectFactory g_globalFactory("globalFactory");

ObjectFactory::ObjectFactory(const String8& name)
{
    m_name = name;
    Register();
}

void ObjectFactory::Register()
{
    if (this != &g_globalFactory)
    {
        Vector<ObjectFactory*>::Iterator end = s_factories.end();
        for (Vector<ObjectFactory*>::Iterator i = s_factories.begin(); i != end; ++i)
        {
            if (m_name.Equals((*i)->m_name, 0))
                return;
        }
        s_factories.push_back(this);
    }
}

void ObjectFactory::Unregister()
{
    if (this != &g_globalFactory)
    {
        Vector<ObjectFactory*>::Iterator end = s_factories.end();
        for (Vector<ObjectFactory*>::Iterator i = s_factories.begin(); i != end; ++i)
        {
            if (*i == this)
            {
                s_factories.erase(i);
                return;
            }
        }
    }
}

void ObjectFactory::Add(u32 id, void* (*create)(), void* (*createAt)(void* memory), u32 unk8, u32 alignment, u32 size,
                        u32 unk18)
{
    Entry entry;
    entry.m_create = create;
    entry.m_createAt = createAt;
    entry.m_unk8 = unk8;
    entry.m_id = id;
    entry.m_alignment = alignment;
    entry.m_size = size;
    entry.m_unk18 = unk18;
    u32 index = m_entries.size();
    u32 key = id;
    m_indices[key] = index;
    m_entries.push_back(entry);
}

}  // namespace engine
