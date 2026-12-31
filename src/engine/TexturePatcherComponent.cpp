#include "TexturePatcherComponent.h"

#include "Actor.h"
#include "Engine.h"
#include "MaterialGraphicComponent.h"
#include "Mesh3DComponent.h"
#include "ResourceKey.h"
#include "Serializer.h"

namespace engine {

void TexturePatcherComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TexturePatcherComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponentTemplate::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void TexturePatcherComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void TexturePatcherComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    ActorComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
    if (serializer.BeginCondition(flags, Serializer::Condition_Data))
    {
        serializer.SerializePath(NULL, m_path0);
        serializer.SerializePath(NULL, m_path4);
        serializer.SerializePath(NULL, m_path6);
        serializer.SerializePath(NULL, m_path7);
    }
    serializer.EndCondition();
}

TexturePatcherComponent::TexturePatcherComponent()
    : m_path0("", 0),
      m_path4("", 0),
      m_path6("", 0),
      m_path7("", 0),
      m_texture0(TextureReference::c_none),
      m_texture4(TextureReference::c_none),
      m_texture6(TextureReference::c_none),
      m_texture7(TextureReference::c_none)
{
}

TexturePatcherComponent::~TexturePatcherComponent() {}

void TexturePatcherComponent::Unk88()
{
    MaterialGraphicComponent* graphic = m_actor->GetComponent<MaterialGraphicComponent>();
    if (graphic)
    {
        if (m_texture0.Get() != TextureReference::c_none.Get())
        {
            graphic->SetTexture(0, TextureReference::c_none);
            m_texture0 = TextureReference::c_none;
        }
        if (m_texture4.Get() != TextureReference::c_none.Get())
        {
            graphic->SetTexture(4, TextureReference::c_none);
            m_texture4 = TextureReference::c_none;
        }
        if (m_texture6.Get() != TextureReference::c_none.Get())
        {
            graphic->SetTexture(6, TextureReference::c_none);
            m_texture6 = TextureReference::c_none;
        }
        if (m_texture7.Get() != TextureReference::c_none.Get())
        {
            graphic->SetTexture(7, TextureReference::c_none);
            m_texture7 = TextureReference::c_none;
        }
        return;
    }
    Mesh3DComponent* mesh = m_actor->GetComponent<Mesh3DComponent>();
    if (mesh)
    {
        if (m_texture0.Get() != TextureReference::c_none.Get())
        {
            mesh->SetTexture(0, TextureReference::c_none);
            m_texture0 = TextureReference::c_none;
        }
        if (m_texture4.Get() != TextureReference::c_none.Get())
        {
            mesh->SetTexture(4, TextureReference::c_none);
            m_texture4 = TextureReference::c_none;
        }
        if (m_texture6.Get() != TextureReference::c_none.Get())
        {
            mesh->SetTexture(6, TextureReference::c_none);
            m_texture6 = TextureReference::c_none;
        }
        if (m_texture7.Get() != TextureReference::c_none.Get())
        {
            mesh->SetTexture(7, TextureReference::c_none);
            m_texture7 = TextureReference::c_none;
        }
    }
}

void TexturePatcherComponent::Update(f32 time)
{
    if (m_texture0.Get() == TextureReference::c_none.Get() && !m_path0.IsDefault())
        m_texture0 = Replace(m_path0, 0);
    if (m_texture4.Get() == TextureReference::c_none.Get() && !m_path4.IsDefault())
        m_texture4 = Replace(m_path4, 4);
    if (m_texture6.Get() == TextureReference::c_none.Get() && !m_path6.IsDefault())
        m_texture6 = Replace(m_path6, 6);
    if (m_texture7.Get() == TextureReference::c_none.Get() && !m_path7.IsDefault())
        m_texture7 = Replace(m_path7, 7);
}

TextureReference TexturePatcherComponent::Replace(const Path& path, u32 index)
{
    TextureReference texture = Singleton<Resources>::s_instance->Find(ResourceKey(path), 0);
    if (texture.Get() != TextureReference::c_none.Get())
    {
        MaterialGraphicComponent* graphic = m_actor->GetComponent<MaterialGraphicComponent>();
        if (graphic)
            graphic->SetTexture(index, texture);
        else
        {
            Mesh3DComponent* mesh = m_actor->GetComponent<Mesh3DComponent>();
            if (mesh)
                mesh->SetTexture(index, texture);
        }
    }
    return texture;
}

}  // namespace engine
