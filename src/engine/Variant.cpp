#include "Variant.h"
#include "Serializer.h"
#include "StringId.h"

namespace engine {

void Variant::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 8);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Variant::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.BeginEnum(NULL, reinterpret_cast<u32&>(m_type));
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_None, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_S32, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_U32, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_U64, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_F32, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_String, NULL);
    serializer.EndEnum();
    switch (m_type)
    {
    case Type_S32:
        serializer.SerializeS32("var", m_s32);
        break;
    case Type_U32:
        serializer.SerializeU32("var", m_u32);
        break;
    case Type_U64:
        serializer.SerializeU64("var", m_u64);
        break;
    case Type_F32:
        serializer.SerializeF32("var", m_f32);
        break;
    case Type_String:
        serializer.SerializeString("var", m_string);
        m_u32 = StringId(m_string).GetValue();
        break;
    }
}

Variant::Variant() : m_type(Type_None), m_string("") { Clear(); }

Variant::Variant(const Variant& x)
{
    m_type = x.m_type;
    *this = x;
}

void Variant::Clear()
{
    m_type = Type_None;
    m_string = "";
}

Variant& Variant::operator=(const Variant& x)
{
    m_type = x.m_type;
    switch (m_type)
    {
    case Type_S32:
        m_s32 = x.m_s32;
        break;
    case Type_U32:
        m_u32 = x.m_u32;
        break;
    case Type_U64:
        m_u64 = x.m_u64;
        break;
    case Type_F32:
        m_f32 = x.m_f32;
        break;
    case Type_String:
        m_u32 = x.m_u32;
        m_string = x.m_string;
        break;
    }
    return *this;
}

}  // namespace engine
