#include "ObjectPath.h"

#include "Serializer.h"

#include <stdio.h>

namespace engine {

void ObjectPath::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ObjectPath::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_levels, flags);
    serializer.SerializeString(NULL, m_name);
    serializer.SerializeS32(NULL, m_isAbsolute);
}

// The names are left out of this version
const char* ObjectPath::Level::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

void ObjectPath::Level::Serialize(Serializer& serializer, u32 flags)
{
    serializer.Unk14(NULL, 0);
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
    serializer.Unk18(NULL, 0);
}

void ObjectPath::Level::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeString(NULL, m_name);
    serializer.SerializeS32(NULL, m_isParent);
}

ObjectPath::ObjectPath() : m_isAbsolute(0) {}

ObjectPath::~ObjectPath() {}

void ObjectPath::GetText(String8& text) const
{
    text.Clear();
    for (const Level* i = m_levels.begin(); i != m_levels.end(); ++i)
    {
        if (i->m_isParent)
            text += "..|";
        else
        {
            text += i->m_name.CStr();
            text += "|";
        }
    }
    text += m_name.CStr();
}

bbool ObjectPath::IsEmpty() const
{
    if (m_levels.size() != 0)
        return 0;
    return m_name.IsEmpty();
}

// The game doesn't call these, but still has their texts. What they did is a guess
bbool ObjectPath::IsSceneName(const String8& name) { return name.Find(".isc", 0, NULL, 0) != NULL; }

bbool ObjectPath::IsParentName(const String8& name) { return name.Equals(".."); }

bbool ObjectPath::operator<(const ObjectPath& x) const { return m_name < x.m_name; }

}  // namespace engine
