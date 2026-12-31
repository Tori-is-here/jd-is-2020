#include "Engine.h"
#include "ResourceManager.h"
#include "SerializeMap.h"
#include "Serializer.h"
#include "TapeCaseComponent.h"

namespace engine {

__declspec(weak) void TapeCase_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TapeCase_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk100))
    {
        SerializeMap(serializer, m_paths);
        if ((flags & 0x40) && !(serializer.m_flags & Serializer::Flag_Unk4))
            Convert();
    }
    serializer.EndCondition();
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
        SerializeVector(serializer, m_groups, flags);
    serializer.EndCondition();
    if ((flags & 0x10000) && !(serializer.m_flags & Serializer::Flag_Unk4))
        RemoveEmpty();
    if ((flags & 0x40) && !(serializer.m_flags & Serializer::Flag_Unk4))
        SetGroups();
}

void TapeCase_Template::Convert()
{
    m_isChanged = 0;
    for (Map<StringId, Path>::Iterator i = m_paths.GetBegin(); i != m_paths.GetEnd(); ++i)
    {
        m_isChanged = 1;
        Group& group = m_groups.push_new();
        TapeCaseEntry& entry = group.m_entries.push_new();
        entry.m_label = i->m_first;
        entry.m_path = i->m_second;
    }
    m_paths.clear();
}

void TapeCase_Template::RemoveEmpty()
{
    for (s32 i = m_groups.size() - 1; i >= 0; --i)
    {
        for (s32 j = m_groups[i].m_entries.size() - 1; j >= 0; --j)
        {
            TapeCaseEntry entry = m_groups[i].m_entries[j];
            Tape* tape = g_engine.m_resources->GetTemplate<Tape>(entry.m_path, ObjectReference());
            u32 count = tape->GetClips().size();
            g_engine.m_resources->ReleaseTemplate(entry.m_path, ObjectReference());
            if (count == 0)
                m_groups[i].m_entries.EraseIndex(j);
        }
        if (m_groups[i].m_entries.size() == 0)
            m_groups.EraseIndex(i);
    }
}

void TapeCase_Template::SetGroups()
{
    for (u32 i = 0; i < m_groups.size(); ++i)
    {
        for (u32 j = 0; j < m_groups[i].m_entries.size(); ++j)
            m_groups[i].m_entries[j].m_group = i;
    }
}

void TapeCase_Template::GetEntries(Vector<TapeCaseEntry*>& entries) const
{
    u32 count = 0;
    for (u32 i = 0; i < m_groups.size(); ++i)
        count += m_groups[i].m_entries.size();
    entries.Reserve(count);
    for (u32 i = 0; i < m_groups.size(); ++i)
    {
        for (u32 j = 0; j < m_groups[i].m_entries.size(); ++j)
            entries.push_back(const_cast<TapeCaseEntry*>(&m_groups[i].m_entries[j]));
    }
}

void TapeCase_Template::Add(const StringId& label, const Path& path, u32 group)
{
    m_isChanged = 1;
    if (group >= m_groups.size())
        m_groups.resize(group + 1);
    TapeCaseEntry& entry = m_groups[group].m_entries.push_new();
    entry.m_label = label;
    entry.m_path = path;
    SetGroups();
}

bbool TapeCase_Template::Contains(const StringId& label) const
{
    for (u32 i = 0; i < m_groups.size(); ++i)
    {
        for (u32 j = 0; j < m_groups[i].m_entries.size(); ++j)
        {
            if (m_groups[i].m_entries[j].m_label == label)
                return 1;
        }
    }
    return 0;
}

}  // namespace engine
