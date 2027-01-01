#include "VideoTextures.h"

#include "Engine.h"
#include "Material.h"
#include "PleoTextureGraphicComponent.h"
#include "ResourceKey.h"
#include "Texture.h"

namespace engine {

// Hides the edges of a video that is zoomed
static TextureReference s_cutoutMask = TextureReference::c_none;

void VideoTextures::Channel::Zoom(const Vec2& position, f32 zoom, f32 aspect)
{
    Vector<PleoTextureGraphicComponent*>::Iterator end = m_components.end();
    for (Vector<PleoTextureGraphicComponent*>::Iterator i = m_components.begin(); i != end; ++i)
    {
        Material* material = (*i)->GetMaterial();
        for (u32 j = 0; j < 2; ++j)
        {
            TextureLayer& layer = material->GetLayer(j);
            if (layer.m_transforms.size() > 2)
                VideoTextures::Zoom(layer, position, aspect, zoom);
        }
        TextureLayer& cutout = material->GetLayer(2);
        if (!cutout.m_isUsed && s_cutoutMask.Get() != TextureReference::c_none.Get())
            AddCutout(*material, cutout);
        if (cutout.m_isUsed)
        {
            VideoTextures::Zoom(cutout, position, aspect, zoom);
            cutout.m_transforms[2].m_scale.m_x = 97.0f / 192.0f;
            cutout.m_transforms[2].m_scale.m_y = 97.0f / 192.0f;
        }
    }
}

void VideoTextures::Zoom(TextureLayer& layer, const Vec2& position, f32 aspect, f32 zoom)
{
    layer.m_transforms[0].m_center.m_x = 0.5f - 0.5f / aspect;
    layer.m_transforms[0].m_center.m_y = 0.0f;
    layer.m_transforms[0].m_scale.m_x = 1.0f / zoom;
    layer.m_transforms[0].m_scale.m_y = 1.0f / zoom;
    layer.m_transforms[1].m_position.m_x = -position.m_x / aspect / zoom;
    layer.m_transforms[1].m_position.m_y = -position.m_y / zoom;
}

void VideoTextures::Channel::AddCutout(Material& material, TextureLayer& layer)
{
    material.SetTexture(6, s_cutoutMask);
    material.GetParameters().m_unk134.m_unk4 = 10;
    layer.m_isUsed = 1;
    layer.m_transforms.resize(3);
    layer.m_unk4 = 3;
    layer.m_unk8 = 3;
    layer.m_unkC = 0;
    layer.m_unk2C = 1;
    layer.m_color = Color::White();
}

static inline TextureReference LoadTexture(const Path& path) 
{
    Resources* resources = GetResources();
    return resources->GetReference(0, path);
}

VideoTextures::VideoTextures()
{
    m_channels.Reserve(c_startCapacity);
    s_cutoutMask = LoadTexture(GetUnk300()->m_paths.Find("cutoutmask"));
    s_cutoutMask.Get()->AddLoadingUser();
}

VideoTextures::~VideoTextures()
{
    Vector<Channel*>::Iterator end = m_channels.end();
    for (Vector<Channel*>::Iterator i = m_channels.begin(); i != end; ++i)
        delete *i;
    m_channels.clear();
}

void VideoTextures::Add(PleoTextureGraphicComponent* x)
{
    Channel* channel = Add(StringId(x->GetChannel()));
    channel->m_components.push_back(x);
}

inline void VideoTextures::Channel::Apply()
{
    if (m_shown)
    {
        m_shown->GetMaterial()->SetTexture(0, m_textures.m_data[0]);
        m_shown->GetMaterial()->SetTexture(4, m_textures.m_data[4]);
    }
}

inline void VideoTextures::Channel::SetShown(PleoTextureGraphicComponent* x)
{
    if (m_shown != x)
    {
        if (m_shown)
        {
            m_shown->GetMaterial()->SetTexture(0, TextureReference::c_none);
            m_shown->GetMaterial()->SetTexture(4, TextureReference::c_none);
        }
        m_shown = x;
        Apply();
    }
}

inline bbool VideoTextures::Channel::IsUnused() const
{
    bbool isUnused = m_components.size() == 0 && !m_shown;
    for (s32 i = 0; isUnused && i < c_textureCount; ++i)
        isUnused = isUnused && !m_textures.m_data[i].Get();
    return isUnused;
}

void VideoTextures::Remove(PleoTextureGraphicComponent* x)
{
    u32 id = x->GetChannel();
    Vector<Channel*>::Iterator i = m_channels.begin();
    Vector<Channel*>::Iterator end = m_channels.end();
    while (i != end && !((*i)->m_id == id))
        ++i;
    if (i != end)
    {
        Channel* channel = *i;
        if (channel->m_shown == x)
            channel->SetShown(NULL);
        Vector<PleoTextureGraphicComponent*>::Iterator j = channel->m_components.begin();
        Vector<PleoTextureGraphicComponent*>::Iterator last = channel->m_components.end();
        while (j != last && *j != x)
            ++j;
        channel->m_components.erase(j);
        if ((*i)->IsUnused())
        {
            delete *i;
            m_channels.erase(i);
        }
    }
}

void VideoTextures::Show(PleoTextureGraphicComponent* x)
{
    Channel* channel = Find(StringId(x->GetChannel()));
    if (channel)
        channel->SetShown(x);
}

void VideoTextures::Hide(PleoTextureGraphicComponent* x)
{
    Channel* channel = Find(StringId(x->GetChannel()));
    if (channel && channel->IsShown(x))
        channel->SetShown(NULL);
}

void VideoTextures::Bind(StringId id, TextureReference texture)
{
    Channel* channel = Add(id);
    channel->m_textures.m_data[0] = texture;
    channel->m_textures.m_data[4] = texture;
    channel->m_textures.m_data[6] = texture;
    channel->m_textures.m_data[7] = texture;
    channel->Apply();
}

void VideoTextures::Unbind(StringId id)
{
    Channel* channel = Find(id);
    if (channel)
    {
        channel->m_textures.m_data[0].Clear();
        channel->m_textures.m_data[4].Clear();
        channel->m_textures.m_data[6].Clear();
        channel->m_textures.m_data[7].Clear();
        channel->Apply();
    }
}

VideoTextures::Channel* VideoTextures::Add(StringId id)
{
    Channel* channel = Find(id);
    if (!channel)
    {
        channel = new (MemoryId_Video) Channel(id);
        m_channels.push_back(channel);
    }
    return channel;
}

VideoTextures::Channel* VideoTextures::Find(StringId id) const
{
    Channel* const* i = m_channels.begin();
    Channel* const* end = i + m_channels.size();
    StringId value = id;
    while (i != end && !((*i)->m_id == value))
        ++i;
    return i != end ? *i : NULL;
}

void VideoTextures::SetAlpha(StringId id, f32 alpha)
{
    Channel* channel = Find(id);
    if (channel)
    {
        for (u32 i = 0; i < channel->m_components.size(); ++i)
            channel->m_components[i]->SetAlpha(alpha);
    }
}

void VideoTextures::Zoom(const StringId& id, const Vec2& position, f32 zoom, f32 aspect)
{
    Channel* channel = Find(id);
    if (channel)
        channel->Zoom(position, zoom, aspect);
}

}  // namespace engine
