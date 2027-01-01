#include "Engine.h"
#include "MaterialTextures.h"
#include "ResourceSet.h"
#include "Serializer.h"

namespace engine {

const MaterialTextures MaterialTextures::c_none;

void MaterialTexturePaths::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void MaterialTexturePaths::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializePathPointer(NULL, m_textures[0]);
    serializer.SerializePathPointer(NULL, m_textures[1]);
    serializer.SerializePathPointer(NULL, m_textures[2]);
    serializer.SerializePathPointer(NULL, m_textures[3]);
    serializer.SerializePathPointer(NULL, m_textures[4]);
    serializer.SerializePathPointer(NULL, m_textures[5]);
    serializer.SerializePathPointer(NULL, m_unk20);
    serializer.SerializePathPointer(NULL, m_textures[6]);
    serializer.SerializePathPointer(NULL, m_textures[7]);
}

MaterialTextures::MaterialTextures() : m_unk20(0) {}

MaterialTextures::MaterialTextures(const MaterialTextures& x) : m_unk20(0) { *this = x; }

MaterialTextures::~MaterialTextures() { Clear(); }

MaterialTextures& MaterialTextures::operator=(const MaterialTextures& x)
{
    Clear();
    for (u32 i = 0; i < c_materialTextureCount; ++i)
    {
        m_textures[i] = x.m_textures[i];
        if (m_textures[i].IsValid())
            Resources::s_instance->AddUser(m_textures[i]);
    }
    m_unk20 = x.m_unk20;
    return *this;
}

void MaterialTextures::Clear()
{
    for (u32 i = 0; i < c_materialTextureCount; ++i)
    {
        if (m_textures[i].IsValid())
        {
            Resources::s_instance->ReleaseReference(m_textures[i]);
            m_textures[i].Clear();
        }
    }
}

void MaterialTextures::Load(const MaterialTexturePaths& paths)
{
    Resources* resources;
    Clear();
    for (u32 i = 0; i < c_materialTextureCount; ++i)
    {
        const Path& path = paths.m_textures[s32(i)].Get();
        if (!path.IsDefault())
        {
            resources = Resources::s_instance;
            TextureReference texture = resources->GetReference(ResourceType_Texture, path);
            m_textures[i] = texture;
        }
    }
}

void MaterialTextures::Set(u32 i, const TextureReference& x)
{
    if (m_textures[i].IsValid())
    {
        Resources::s_instance->ReleaseReference(m_textures[i]);
        m_textures[i] = TextureReference::c_none;
    }
    if (x.IsValid())
    {
        m_textures[i] = x;
        Resources::s_instance->AddUser(m_textures[i]);
    }
}

void MaterialTextures::AddTo(ResourceSet* resources) const
{
    for (u32 i = 0; i < c_materialTextureCount; ++i)
        resources->Add(TextureReference(m_textures[i]));
}

void MaterialTextures::RemoveFrom(ResourceSet* resources) const
{
    for (u32 i = 0; i < c_materialTextureCount; ++i)
        resources->Remove(TextureReference(m_textures[i]));
}

// Always, in this version of the game
bbool MaterialTextures::IsLoaded() const
{
    for (u32 i = 0; i < c_materialTextureCount; ++i)
    {
        if (m_textures[i].IsValid())
            return 1;
    }
    return 1;
}

}  // namespace engine
