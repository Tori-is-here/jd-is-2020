#include "ContextIconsManager.h"

#include "Engine.h"
#include "ResourceManager.h"

#include <stdio.h>

namespace engine {

ContextIconsManager::ContextIconsManager()
    : m_template(NULL), m_unk1C(-1), m_unk20(-1), m_unk24(-1), m_unk28(-1), m_unk2C(0), m_unk30(0)
{
}

ContextIconsManager::~ContextIconsManager()
{
    ResourceManager* resources = g_engine.m_resources;
    if (resources && !m_path.IsDefault())
        resources->ReleaseTemplate(m_path, ObjectReference());
}

void ContextIconsManager::Init()
{
    m_path = GetUnk300()->m_paths.Find("contexticons");
    if (!m_path.IsDefault())
        m_template = g_engine.m_resources->GetTemplate<ContextIconsManager_Template>(m_path, ObjectReference());
}

void ContextIconsManager::Update()
{
    if (IsChanged())
        Refresh();
}

const String8& ContextIconsManager::GetIcon(u32 controller, s32 button) const
{
    if (button >= c_buttons || button == -1)
        button = 0;
    if (controller >= c_controllers)
        controller = 0;
    if (!m_template)
        return String8::c_empty;
    return m_template->GetIcon(controller, button);
}

void ContextIconsManager_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void ContextIconsManager_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_unk30);
    SerializeLocalisationIds(serializer, m_texts);
    SerializeVector(serializer, m_icons, flags);
}

const char* ContextIconsManager_Template::Icons::GetTypeName() { return MakeTypeName(); }

const char* ContextIconsManager_Template::Icons::MakeTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

void ContextIconsManager_Template::Icons::Serialize(Serializer& serializer, u32 flags)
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

void ContextIconsManager_Template::Icons::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeStrings(serializer, m_names);
}

ContextIconsManager_Template::ContextIconsManager_Template() {}

ContextIconsManager_Template::~ContextIconsManager_Template() {}

bbool ContextIconsManager::IsChanged() const { return 0; }

void ContextIconsManager::Refresh() {}

}  // namespace engine
