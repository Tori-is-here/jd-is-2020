#pragma inline_depth(6)
#include "GFXMaterialShader_Template.h"
#include "Serializer.h"

namespace engine {

GFXMaterialShader_Template GFXMaterialShader_Template::s_default;

template <>
inline const char* ShaderParameters<4, 1, 5>::GetTypeName() { return NULL; }

template <>
inline void ShaderParameters<4, 1, 5>::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

template <>
void ShaderParameters<4, 1, 5>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_floats[0]);
    serializer.SerializeF32(NULL, m_floats[1]);
    serializer.SerializeF32(NULL, m_floats[2]);
    serializer.SerializeF32(NULL, m_floats[3]);
    serializer.SerializeS32(NULL, m_integers[0]);
    serializer.SerializeF32(NULL, m_vectors[0].m_x);
    serializer.SerializeF32(NULL, m_vectors[0].m_y);
    serializer.SerializeF32(NULL, m_vectors[0].m_z);
    serializer.SerializeF32(NULL, m_vectors[0].m_w);
    if (serializer.BeginCondition(flags, 0x100))
    {
        // The same numbers under their older names
        serializer.SerializeF32(NULL, m_floats[0]);
        serializer.SerializeF32(NULL, m_floats[1]);
        serializer.SerializeF32(NULL, m_floats[2]);
        serializer.SerializeF32(NULL, m_floats[3]);
        serializer.SerializeS32(NULL, m_integers[0]);
        serializer.SerializeF32(NULL, m_floats[0]);
        serializer.SerializeF32(NULL, m_floats[0]);
        serializer.SerializeF32(NULL, m_floats[1]);
        serializer.SerializeF32(NULL, m_floats[2]);
        serializer.SerializeS32(NULL, m_integers[0]);
    }
    serializer.EndCondition();
}

void MaterialShaderUnk34::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialShaderUnk34::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_unk0);
    serializer.SerializeF32(NULL, m_unk4);
    serializer.SerializeF32(NULL, m_unk8);
    serializer.SerializeF32(NULL, m_unkC);
    serializer.SerializeF32(NULL, m_unk10);
    serializer.SerializeS32(NULL, m_unk14);
    serializer.SerializeS32(NULL, m_unk18);
    serializer.SerializeS32(NULL, m_unk1C);
    serializer.SerializeColorInteger(NULL, m_color);
    SerializeMember(serializer, m_bounds, flags);
    serializer.SerializeF32(NULL, m_unk34);
}

MaterialShaderUnk34::MaterialShaderUnk34() : m_unk0(0.0f), m_unk4(0.0f), m_unk8(0.0f), m_unkC(0.0f), m_unk10(0.0f), m_unk14(0), m_unk18(0), m_unk1C(0), m_color(0), m_unk34(0.0f) {}

void TextureTransform::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TextureTransform::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_position.m_x);
    serializer.SerializeF32(NULL, m_position.m_y);
    serializer.SerializeS32(NULL, m_movesX);
    serializer.SerializeS32(NULL, m_movesY);
    serializer.SerializeF32(NULL, m_angle);
    serializer.SerializeF32(NULL, m_rotationCenter.m_x);
    serializer.SerializeF32(NULL, m_rotationCenter.m_y);
    serializer.SerializeS32(NULL, m_rotates);
    serializer.SerializeF32(NULL, m_scale.m_x);
    serializer.SerializeF32(NULL, m_scale.m_y);
    serializer.SerializeF32(NULL, m_center.m_x);
    serializer.SerializeF32(NULL, m_center.m_y);
}

void TextureTransform::GetMatrix(Matrix44& result, f32 time)
{
    if (m_rotates)
        result.SetRotationZ(m_angle * time);
    else
        result.SetRotationZ(m_angle);

    Matrix44 scaling;
    Vec4 axis __attribute__((aligned(16)));
    axis.m_x = result.m_rows[0].m_x;
    axis.m_y = result.m_rows[0].m_y;
    Vec3 position(m_rotationCenter.m_x * (1.0f - axis.m_x) + m_rotationCenter.m_y * axis.m_y, m_rotationCenter.m_y * (1.0f - axis.m_x) - m_rotationCenter.m_x * axis.m_y, 0.0f);

    Vec4 scale;
    scale = MakeVec4(m_scale.GetX(), m_scale.GetY(), 1.0f, 1.0f);
    result.SetPosition(position);
    scaling.m_rows[0].m_y = 0.0f;
    scaling.m_rows[0].m_z = 0.0f;
    scaling.m_rows[0].m_w = 0.0f;
    scaling.m_rows[1].m_x = 0.0f;
    scaling.m_rows[1].m_z = 0.0f;
    scaling.m_rows[1].m_w = 0.0f;
    scaling.m_rows[2].m_x = 0.0f;
    scaling.m_rows[2].m_y = 0.0f;
    scaling.m_rows[2].m_w = 0.0f;
    scaling.m_rows[0].m_x = scale.m_x;
    scaling.m_rows[1].m_y = scale.m_y;
    scaling.m_rows[2].m_z = scale.m_z;
    Vec3 offset(m_center.m_x * (1.0f - m_scale.m_x), m_center.m_y * (1.0f - m_scale.m_y), 0.0f);
    scaling.SetPosition(offset);
    Multiply(result, result, scaling);

    Vec3 move(m_position.m_x, m_position.m_y, 0.0f);
    if (m_movesX)
        move.m_x = m_position.m_x * time;
    if (m_movesY)
        move.m_y = m_position.m_y * time;
    move += GetXyz(result.m_rows[3]);
    result.SetPosition(move);
}

void TextureLayer::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeS32(NULL, m_isUsed);
    serializer.BeginEnum(NULL, m_unk4);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    serializer.EndEnum();
    serializer.BeginEnum(NULL, m_unk8);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    serializer.EndEnum();
    serializer.SerializeS32(NULL, m_unkC);
    serializer.SerializeColor(NULL, m_color);
    serializer.BeginEnum(NULL, m_unk2C);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    serializer.EndEnum();
    SerializeVector(serializer, m_transforms, flags);
    if (flags & 0x40 && !(serializer.GetFlags() & Serializer::Flag_Unk4))
        m_isUsedByDefault = m_isUsed;
}

inline void TextureLayer::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TextureLayer::GetMatrix(Matrix44& result, f32 time) const
{
    result.SetIdentity();
    for (const TextureTransform* i = m_transforms.begin(); i != m_transforms.end(); ++i)
    {
        Matrix44 matrix;
        TextureTransform transform = *i;
        transform.GetMatrix(matrix, time);
        Multiply(result, result, matrix);
    }
}

void GFXMaterialShader_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void GFXMaterialShader_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_unk30);
    serializer.SerializeS32(NULL, m_unkB0);
    serializer.SerializeS32(NULL, m_unkB4);
    serializer.SerializeS32(NULL, m_unkB8);
    serializer.SerializeS32(NULL, m_unkBC);
    serializer.SerializeU32(NULL, m_unkC0);
    serializer.SerializeS32(NULL, m_unkC4);
    serializer.SerializeS32(NULL, m_unkC8);
    SerializeVector(serializer, m_unk34, flags);
    serializer.BeginEnum(NULL, m_unkA8);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(7, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(10, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(11, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(12, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(13, NULL);
    serializer.EndEnum();
    serializer.BeginEnum(NULL, m_unkAC);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    serializer.EndEnum();
    SerializeMember(serializer, m_parameters, flags);
    serializer.BeginEnum(NULL, m_unk40);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(7, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(8, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(9, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(10, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(11, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(12, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(13, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(14, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(15, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(16, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(17, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(18, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(19, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(21, NULL);
    serializer.EndEnum();
    SerializeMember(serializer, m_layers[0], flags);
    serializer.BeginEnum(NULL, m_unkCC);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(7, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(8, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(9, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(10, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(11, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(12, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(13, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(14, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(15, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(16, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(17, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(18, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(19, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(21, NULL);
    serializer.EndEnum();
    SerializeMember(serializer, m_layers[1], flags);
    serializer.BeginEnum(NULL, m_unkD0);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(7, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(8, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(9, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(10, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(11, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(12, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(13, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(14, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(15, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(16, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(17, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(18, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(19, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(21, NULL);
    serializer.EndEnum();
    SerializeMember(serializer, m_layers[2], flags);
    serializer.BeginEnum(NULL, m_unkD4);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(0, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(1, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(2, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(3, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(4, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(5, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(6, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(7, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(8, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(9, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(10, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(11, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(12, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(13, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(14, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(15, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(16, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(17, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(18, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(19, NULL);
    if (serializer.GetFlags() & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(21, NULL);
    serializer.EndEnum();
    SerializeMember(serializer, m_layers[3], flags);
}

GFXMaterialShader_Template::GFXMaterialShader_Template() : m_unk30(0), m_unk40(2), m_unkA8(0), m_unkAC(0), m_unkB0(1), m_unkB4(0), m_unkB8(0), m_unkBC(0), m_unkC0(0x80), m_unkC4(0), m_unkC8(0)
{
    m_unkCC = 2;
    m_unkD0 = 2;
    m_unkD4 = 2;
}

GFXMaterialShader_Template::~GFXMaterialShader_Template() {}

}  // namespace engine
