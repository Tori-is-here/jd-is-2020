#include "CameraGraphicComponent.h"

#include "Engine.h"
#include "Serializer.h"

namespace engine {

// Merged with the same function of AnimLightComponent, which is not linked yet
__declspec(weak) void CameraGraphicComponent::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraGraphicComponent::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicComponent::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void CameraGraphicComponent_Template::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void CameraGraphicComponent_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    MaterialGraphicComponent_Template::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

void CameraGraphicComponent::Unk64()
{
    if (g_engine.m_camera)
        g_engine.m_camera->AddUser(this);
}

void CameraGraphicComponent::Unk68()
{
    if (g_engine.m_camera)
        g_engine.m_camera->RemoveUser(this);
}

void CameraGraphicComponent::Unk88() { m_mesh.GetMaterial(0).SetTexture(0, TextureReference::c_none); }

void CameraGraphicComponent::Update(f32 time)
{
    MaterialGraphicComponent::Update(time);
    if (g_engine.m_camera)
    {
        const TextureReference& texture = g_engine.m_camera->GetTexture();
        m_mesh.GetMaterial(0).SetTexture(0, texture);
    }
}

}  // namespace engine
