#include "Texture.h"

#include "Engine.h"
#include "GfxAdapter.h"

namespace engine {

char TextureHeader::s_magic[4] = "TEX";

Texture::Texture(const Path& path)
    : Resource(path), m_data(NULL), m_unk98(0), m_unk9C(0), m_unkA0(0), m_unkA4(1.0f), m_unkA8(1.0f), m_unkAC(1), m_unkB0(0), m_unkB4(0.5f),
      m_unkB8(0.25f), m_unkBC(1.0f), m_atlas(NULL), m_unkC4(NULL), m_unkC8(0), m_wrapX(0), m_wrapY(0), m_unkCE(1), m_width(0), m_height(0)
{
}

void Texture::Unk2C() { Unk2D877C(); }

void Texture::Unk2D877C()
{
    m_atlas = GetUnk2EC()->GetAtlas(GetPath());
    m_unkCE = 0;
}

void Texture::UnloadData()
{
    GetGfx()->DestroyTextureMemory(this);
    m_data = NULL;
    delete m_unkC4;
    m_unkC4 = NULL;
}

bbool Texture::Load()
{
    return !IsLoaded() ? GetGfx()->LoadTexture(this, GetPath()) : 1;
}

void Texture::SetHeader(const TextureHeader& header)
{
    u32 count = header.m_width * header.m_height * header.m_depth;
    if (count)
    {
        m_unkB4 = f32(header.m_unk20) / f32(count);
        m_unkB8 = f32(header.m_unk24) / f32(count);
    }
    m_wrapX = header.m_wrapX;
    m_wrapY = header.m_wrapY;
}

BlankTexture::BlankTexture(const Path& path) : Texture(path) { FillMemory(m_memories, 0, sizeof(m_memories)); }

BlankTexture::~BlankTexture() { UnloadData(); }

void BlankTexture::UnloadData()
{
    if (m_memories[0])
    {
        for (u32 i = 0; i < c_memoryCount; ++i)
        {
            m_data = m_memories[i];
            GetGfx()->DestroyTextureMemory(this);
            m_memories[i] = NULL;
        }
    }
    else
        GetGfx()->DestroyTextureMemory(this);
    Texture::UnloadData();
}

Texture* CreateBlankTexture(const TextureSettings& settings, const Path& path)
{
    Texture* texture = GetResources()->Acquire(ResourceType_Texture, ResourceKey(path));
    if (texture->GetLoadingUserCount() == 1)
        static_cast<BlankTexture*>(texture)->Create(settings);
    return texture;
}

void DestroyBlankTexture(Texture* x)
{
    if (x->GetLoadingUserCount() == 1)
        x->UnloadData();
    GetResources()->Release(x);
}

void BlankTexture::Create(const TextureSettings& settings)
{
    if (settings.m_type == 2)
    {
        for (u32 i = 0; i < c_memoryCount; ++i)
        {
            GetGfx()->CreateTextureMemory(this, settings.m_width, settings.m_height, 1, settings.m_format, 1, 1);
            m_memories[i] = m_data;
        }
    }
    else
    {
        GetGfx()->CreateTextureMemory(this, settings.m_width, settings.m_height, 1, settings.m_format, 3, settings.m_type == 1);
        m_memories[0] = NULL;
    }
}

}  // namespace engine
