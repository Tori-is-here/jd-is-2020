#include "Engine.h"
#include "Material.h"
#include "MaterialShaderList.h"
#include "ResourceSet.h"
#include "Serializer.h"

namespace engine {

static inline bbool IsDefault(const GFXMaterialShader_Template* shader) { return shader == &GFXMaterialShader_Template::s_default; }

inline TextureMovement::TextureMovement() : m_frame(g_engine.m_frame), m_flags(0), m_angularSpeed(0.0f), m_unk24(0.0f)
{
    m_position = Vec2::c_zero;
    m_unkC = Vec2::c_zero;
    m_speed = Vec2::c_zero;
    m_scale = Vec2::c_one;
}

inline void Material::ReleaseShader()
{
    if (!IsDefault(m_shader))
        MaterialShaderList::GetInstance().OnReleased(m_shader);
}

Material::Material()
    : m_shader(&GFXMaterialShader_Template::s_default),
      m_parameters(NULL),
      m_unkA4(m_shader->m_unk40),
      m_unkA8(m_shader->m_unkA8),
      m_unkAC(0),
      m_unkB0(0),
      m_unkB4(c_useShader),
      m_unkB8(c_useShader),
      m_hasWave(0),
      m_waveSize(Vec3(0.0f, 0.0f, 0.0f)),
      m_waveSpeed(1.0f),
      m_unkD0(0),
      m_atlasTexture(0)
{
}

Material::Material(const Material& x)
    : m_textures(x.m_textures),
      m_shader(x.m_shader),
      m_parameters(NULL),
      m_unkA4(x.m_unkA4),
      m_unkA8(x.m_unkA8),
      m_unkAC(x.m_unkAC),
      m_unkB0(x.m_unkB0),
      m_unkB4(x.m_unkB4),
      m_unkB8(x.m_unkB8),
      m_hasWave(x.m_hasWave),
      m_waveSize(x.m_waveSize),
      m_waveSpeed(x.m_waveSpeed),
      m_unkD0(x.m_unkD0),
      m_atlasTexture(x.m_atlasTexture),
      m_atlasPath(x.m_atlasPath)
{
    if (!IsDefault(m_shader))
        MaterialShaderList::GetInstance().OnUsed(m_shader);
    m_movements[0] = x.m_movements[0];
    m_movements[1] = x.m_movements[1];
    m_unk8C = x.m_unk8C;
    if (x.m_parameters)
    {
        CreateParameters();
        *m_parameters = *x.m_parameters;
    }
}

Material::~Material()
{
    ReleaseShader();
    DeleteParameters();
}

Material& Material::operator=(const Material& x)
{
    m_textures = x.m_textures;
    ReleaseShader();
    m_shader = x.m_shader;
    if (!IsDefault(m_shader))
        MaterialShaderList::GetInstance().OnUsed(m_shader);
    m_movements[0] = x.m_movements[0];
    m_movements[1] = x.m_movements[1];
    m_unkA4 = x.m_unkA4;
    m_unkA8 = x.m_unkA8;
    m_unkAC = x.m_unkAC;
    m_unk8C = x.m_unk8C;
    m_unkB4 = x.m_unkB4;
    m_unkB8 = x.m_unkB8;
    m_unkB0 = x.m_unkB0;
    m_hasWave = x.m_hasWave;
    m_waveSize = x.m_waveSize;
    m_waveSpeed = x.m_waveSpeed;
    m_unkD0 = x.m_unkD0;
    if (x.m_parameters)
    {
        CreateParameters();
        *m_parameters = *x.m_parameters;
    }
    else
        m_parameters = NULL;
    m_atlasTexture = x.m_atlasTexture;
    m_atlasPath = x.m_atlasPath;
    return *this;
}

void Material::SetShader(GFXMaterialShader_Template* shader)
{
    if (shader && !IsDefault(shader))
    {
        if (IsDefault(m_shader))
            MaterialShaderList::GetInstance().OnUsed(shader);
        m_shader = shader;
    }
    else
    {
        ReleaseShader();
        m_shader = &GFXMaterialShader_Template::s_default;
    }
    UpdateShader();
}

void Material::SetTextures(const MaterialTextures& x) { m_textures = x; }

void Material::UpdateShader()
{
    m_unkA4 = m_shader->m_unk40;
    m_unkA8 = m_shader->m_unkA8;
    DeleteParameters();
}

inline bool MaterialTextures::operator==(const MaterialTextures& x) const
{
    return IsEqual(m_textures, m_textures + c_materialTextureCount, x.m_textures) && m_unk20 == x.m_unk20;
}

bbool Material::operator==(const Material& x) const
{
    return m_textures == x.m_textures && m_shader == x.m_shader && m_unkA4 == x.m_unkA4 && m_movements[0] == x.m_movements[0] && m_movements[1] == x.m_movements[1]
        && GetShaderParameters() == x.GetShaderParameters() && m_unkA8 == x.m_unkA8 && m_unkB0 == x.m_unkB0 && GetUnkB4() == x.GetUnkB4() && GetUnkB8() == x.GetUnkB8()
        && m_hasWave == x.m_hasWave && m_waveSize == x.m_waveSize && m_atlasTexture == x.m_atlasTexture && m_atlasPath == x.m_atlasPath && m_unkD0 == x.m_unkD0
        && m_waveSpeed == x.m_waveSpeed;
}

void Material::CreateParameters()
{
    if (!m_parameters)
    {
        m_parameters = new (MemoryId_Material) MaterialParameters;
        m_parameters->m_values = m_shader->m_parameters;
        for (u32 i = 0; i < MaterialValues::c_layerCount; ++i)
            m_parameters->m_layers[i] = m_shader->GetLayer(i);
        m_parameters->m_unk134.m_unk0 = m_shader->m_unkCC;
        m_parameters->m_unk134.m_unk4 = m_shader->m_unkD0;
        m_parameters->m_unk13C = m_shader->m_unkD4;
    }
}

void SerializedMaterial::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void SerializedMaterial::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_paths, flags);
    serializer.SerializeU32(NULL, m_atlasTexture);
    serializer.SerializePath(NULL, m_atlasPath);
    serializer.SerializePath(NULL, m_shaderPath);
    SerializeMember(serializer, m_unk8C, flags);
    serializer.SerializeS32(NULL, m_unkB0);
    serializer.SerializeU32(NULL, m_unkB4);
    serializer.SerializeU32(NULL, m_unkB8);
}

SerializedMaterial::SerializedMaterial() {}

void SerializedMaterial::Load(ResourceSet* resources)
{
    m_textures.Load(m_paths);
    SetShader(MaterialShaderList::GetInstance().Load(m_shaderPath));
    if (resources)
        AddTextures(resources);
}

void SerializedMaterial::Unload(ResourceSet* resources)
{
    if (resources)
        RemoveTextures(resources);
    m_textures.Clear();
    GFXMaterialShader_Template* shader = m_shader;
    SetShader(&GFXMaterialShader_Template::s_default);
    MaterialShaderList::GetInstance().Unload(shader);
}

template <>
void ShaderParameters<1, 1, 1>::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

template <>
void ShaderParameters<1, 1, 1>::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeF32(NULL, m_floats[0]);
}

}  // namespace engine
