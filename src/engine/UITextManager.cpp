#include "UITextManager.h"

#include "Engine.h"
#include "ResourceManager.h"

#include <stdio.h>

namespace engine {

UITextManager::UITextManager() : m_template(NULL), m_effects(NULL)
{
    if (g_engine.m_events)
        g_engine.m_events->AddListener(0x01F5608C, this);
}

UITextManager::~UITextManager()
{
    if (g_engine.m_events)
        g_engine.m_events->RemoveListener(0x01F5608C, this);
    ResourceManager* resources = g_engine.m_resources;
    if (resources && !m_path.IsDefault())
        resources->ReleaseTemplate(m_path, ObjectReference());
    resources = g_engine.m_resources;
    if (resources && !m_effectsPath.IsDefault())
        resources->ReleaseTemplate(m_effectsPath, ObjectReference());
}

void UITextManager::Init()
{
    m_path = GetUnk300()->m_paths.Find("uitextconfig");
    if (!m_path.IsDefault())
    {
        UITextManager_Template* x = g_engine.m_resources->GetTemplate<UITextManager_Template>(m_path, ObjectReference());
        if (x)
            m_template = x;
    }
    m_effectsPath = GetUnk300()->m_paths.Find("fonteffectpreset");
    if (!m_effectsPath.IsDefault())
    {
        FontEffectList_Template* x =
            g_engine.m_resources->GetTemplate<FontEffectList_Template>(m_effectsPath, ObjectReference());
        if (x)
            m_effects = x;
    }
}

// The game never calls this
String8& UITextManager::GetText(u32 id) { return m_texts[id]; }

UITextManager_Template::Style* UITextManager::FindStyle(StringId id)
{
    if (!m_template)
        return NULL;
    return m_template->Find(id);
}

FontEffect* UITextManager::FindEffect(StringId id) { return m_effects->Find(id); }

void UITextManager_Template::Style::Serialize(Serializer& serializer, u32 flags)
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

void UITextManager_Template::Style::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_id);
    serializer.SerializePath(NULL, m_font);
    serializer.SerializeF32(NULL, m_unk1C);
}

__declspec(weak) void UITextManager_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

// Nothing is inlined into the list's code here, so the function must have been
// past the compiler's limit
#pragma push
#pragma inline_max_total_size(400)
void UITextManager_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    SharedTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    SerializeVector(serializer, m_styles, flags);
}
#pragma pop

const char* UITextManager_Template::Style::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

UITextManager_Template::Style* UITextManager_Template::Find(StringId id)
{
    if (id.IsValid())
    {
        for (Vector<Style>::Iterator i = m_styles.begin(); i != m_styles.end(); ++i)
        {
            if (i->m_id == id)
                return &*i;
        }
    }
    return NULL;
}

void FontEffect::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeId(NULL, m_id);
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_2, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_3, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_4, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_5, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_6, NULL);
    serializer.EndEnum();
    serializer.SerializeF32(NULL, m_unk8);
    serializer.SerializeF32(NULL, m_unkC);
    serializer.SerializeF32(NULL, m_unk10);
    serializer.SerializeF32(NULL, m_unk14);
    serializer.SerializeF32(NULL, m_unk18);
    serializer.SerializeF32(NULL, m_unk1C);
    serializer.SerializeS32(NULL, m_unk20);
    serializer.SerializeF32(NULL, m_unk24);
    serializer.SerializeF32(NULL, m_unk28);
    serializer.SerializeF32(NULL, m_unk2C);
    serializer.SerializeF32(NULL, m_unk30);
    serializer.SerializeF32(NULL, m_unk34);
    serializer.SerializeF32(NULL, m_unk38.m_unk0);
    serializer.SerializeF32(NULL, m_unk38.m_unk4);
    serializer.SerializeF32(NULL, m_unk38.m_unk8);
    serializer.SerializeF32(NULL, m_unk44.m_unk0);
    serializer.SerializeF32(NULL, m_unk44.m_unk4);
    serializer.SerializeF32(NULL, m_unk44.m_unk8);
    serializer.SerializeF32(NULL, m_unk50.m_unk0);
    serializer.SerializeF32(NULL, m_unk50.m_unk4);
    serializer.SerializeF32(NULL, m_unk50.m_unk8);
    serializer.SerializeF32(NULL, m_unk5C.m_unk0);
    serializer.SerializeF32(NULL, m_unk5C.m_unk4);
    serializer.SerializeF32(NULL, m_unk5C.m_unk8);
}

inline void FontEffect::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

__declspec(weak) void FontEffectList_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void FontEffectList_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_effects, flags);
}

FontEffect* FontEffectList_Template::Find(StringId id)
{
    for (u32 i = 0; i < m_effects.size(); ++i)
    {
        if (m_effects[i].HasId(id))
            return &m_effects[i];
    }
    return NULL;
}

}  // namespace engine
