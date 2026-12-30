#include "CameraModifier.h"

namespace engine {

void CameraModifier::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraModifier::SerializeMembers(Serializer& serializer, u32 flags)
{
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializeS32(NULL, m_priority);
        serializer.SerializeVec3(NULL, m_offset);
        serializer.SerializeVec3(NULL, m_unk30);
        serializer.SerializeF32(NULL, m_startBlend);
        serializer.SerializeF32(NULL, m_endBlend);
        serializer.SerializeVec2(NULL, m_unkC);
        serializer.Unk60(NULL, reinterpret_cast<u8&>(m_unk14));
        serializer.Unk80(NULL, reinterpret_cast<u32&>(m_unk18));
        serializer.SerializeF32(NULL, m_unk1C);
        serializer.BeginEnum(NULL, m_unk20);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(0, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(1, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(2, NULL);
        if (serializer.m_flags & Serializer::Flag_Unk2)
            serializer.DescribeEnumValue(3, NULL);
        serializer.EndEnum();
        serializer.Unk60(NULL, reinterpret_cast<u8&>(m_limitsLeft));
        serializer.Unk60(NULL, reinterpret_cast<u8&>(m_limitsRight));
        serializer.Unk60(NULL, reinterpret_cast<u8&>(m_limitsTop));
        serializer.Unk60(NULL, reinterpret_cast<u8&>(m_limitsBottom));
        serializer.Unk60(NULL, reinterpret_cast<u8&>(m_unk8));
        SerializeMember(serializer, m_left, flags);
        SerializeMember(serializer, m_right, flags);
        SerializeMember(serializer, m_top, flags);
        SerializeMember(serializer, m_bottom, flags);
    }
    serializer.EndCondition();
}

void CameraModifier_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraModifier_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_unk0);
    serializer.SerializeF32(NULL, m_unk4);
    serializer.SerializeVec3(NULL, m_unkE8);
    serializer.SerializeVec3(NULL, m_unkF4);
    serializer.SerializeVec3(NULL, m_unk100);
    serializer.SerializeF32(NULL, m_unkD8);
    serializer.SerializeF32(NULL, m_unkDC);
    serializer.SerializeVec3(NULL, m_offset);
    serializer.SerializeVec3(NULL, m_unk10C);
    serializer.Unk80(NULL, reinterpret_cast<u32&>(m_fieldOfView));
    serializer.SerializeS32(NULL, m_unk8);
    serializer.SerializeF32(NULL, m_unk20);
    serializer.SerializeF32(NULL, m_unk24);
    serializer.SerializeVec2(NULL, m_unk28);
    serializer.SerializeVec2(NULL, m_unk30);
    serializer.SerializeF32(NULL, m_unk38);
    serializer.SerializeVec2(NULL, m_unk3C);
    serializer.SerializeVec2(NULL, m_unk44);
    serializer.SerializeVec2(NULL, m_unk4C);
    serializer.SerializeVec2(NULL, m_unk54);
    serializer.SerializeVec2(NULL, m_unk5C);
    serializer.SerializeVec2(NULL, m_unk64);
    serializer.SerializeVec2(NULL, m_unk6C);
    serializer.SerializeVec2(NULL, m_unk74);
    serializer.SerializeVec2(NULL, m_unk7C);
    serializer.SerializeVec2(NULL, m_unk84);
    serializer.SerializeVec2(NULL, m_unk8C);
    serializer.SerializeF32(NULL, m_unk94);
    serializer.SerializeF32(NULL, m_unk98);
    serializer.SerializeVec2(NULL, m_unkAC);
    serializer.SerializeVec2(NULL, m_unkB4);
    serializer.SerializeVec2(NULL, m_unk9C);
    serializer.SerializeVec2(NULL, m_unkA4);
    serializer.SerializeVec2(NULL, m_unkBC);
    serializer.SerializeF32(NULL, m_unkC4);
    serializer.SerializeF32(NULL, m_unkC8);
    serializer.SerializeF32(NULL, m_unk14C);
    serializer.SerializeF32(NULL, m_unk150);
    serializer.SerializeF32(NULL, m_unkE4);
    serializer.SerializeF32(NULL, m_unkE0);
    serializer.SerializeF32(NULL, m_unk11C);
    serializer.SerializeF32(NULL, m_unk118);
    serializer.SerializeVec2(NULL, m_unk120);
    serializer.SerializeVec2(NULL, m_unk128);
    serializer.SerializeF32(NULL, m_unk130);
    serializer.SerializeF32(NULL, m_unk134);
    serializer.SerializeF32(NULL, m_unk138);
    serializer.SerializeF32(NULL, m_unk13C);
    serializer.SerializeF32(NULL, m_unk140);
    serializer.SerializeF32(NULL, m_unk144);
    serializer.SerializeF32(NULL, m_unk148);
    serializer.SerializeF32(NULL, m_unk154);
    serializer.SerializeF32(NULL, m_unk158);
    serializer.SerializeS32(NULL, m_unkC);
    serializer.SerializeS32(NULL, m_unk10);
    serializer.SerializeS32(NULL, m_isVertical);
    serializer.SerializeS32(NULL, m_isFree);
}

void CameraModifierValues::SetTemplate(const CameraModifier_Template* t)
{
    m_template = t;
    if (t)
    {
        m_unk10 = t->m_unkD8;
        m_unk14 = t->m_unkDC;
        m_unk58 = t->m_unk8;
        m_unk78 = t->m_unkC;
        m_offset = t->m_offset;
        m_unk24 = t->m_unk10C;
        if (t->m_fieldOfView.m_radians > 0.0f)
        {
            m_fieldOfView = t->m_fieldOfView.m_radians;
            m_templateSetters.push_back(SetFieldOfView);
        }
        if (FLT_MAX != m_template->m_unk4)
        {
            m_unk50 = m_template->m_unk4;
            m_templateSetters.push_back(SetUnk50);
        }
        if (FLT_MAX != m_template->m_unk0)
        {
            m_unk54 = m_template->m_unk0;
            m_templateSetters.push_back(SetUnk54);
        }
        if (FLT_MAX != m_template->m_unk138)
        {
            m_unk84 = m_template->m_unk138;
            m_templateSetters.push_back(SetUnk84);
        }
        if (FLT_MAX != m_template->m_unk13C)
        {
            m_unk88 = m_template->m_unk13C;
            m_templateSetters.push_back(SetUnk88);
        }
        if (FLT_MAX != m_template->m_unk140)
        {
            m_unk8C = m_template->m_unk140;
            m_templateSetters.push_back(SetUnk8C);
        }
    }
}

void CameraModifierValues::Init(const CameraModifier* settings, const CameraModifier_Template* t)
{
    m_templateSetters.clear();
    m_setters.clear();
    SetTemplate(t);
    m_settings = settings;
    m_direction = Vec2::c_right;
    if (settings)
    {
        m_limitsLeft = settings->m_limitsLeft;
        m_limitsRight = settings->m_limitsRight;
        m_limitsTop = settings->m_limitsTop;
        m_limitsBottom = settings->m_limitsBottom;
        m_unk6C = settings->m_unk8;
        m_offset = settings->m_offset;
        m_unk24 = settings->m_unk30;
        if (m_limitsLeft || m_limitsRight || m_limitsTop || m_limitsBottom)
        {
            m_setters.push_back(SetLimitsLeft);
            m_setters.push_back(SetLimitsRight);
            m_setters.push_back(SetLimitsTop);
            m_setters.push_back(SetLimitsBottom);
            m_setters.push_back(SetUnk6C);
        }
    }
    else
    {
        m_limitsLeft = 0;
        m_limitsRight = 0;
        m_limitsTop = 0;
        m_limitsBottom = 0;
        m_unk6C = 0;
    }
}

}  // namespace engine
