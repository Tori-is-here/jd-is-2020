#include "MaterialGraphicClip.h"

#include "Actor.h"
#include "MaterialGraphicComponent.h"
#include "Mesh3DComponent.h"
#include "SingleInstanceMesh3DComponent.h"

namespace engine {

void MaterialGraphicClipPlayer::ApplyToLayers(void* values)
{
    Actor* const* i;
    MaterialGraphicClip* clip = static_cast<MaterialGraphicClip*>(m_clip);
    const Vector<Actor*>& actors = GetActors();
    for (i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        if (MaterialGraphicComponent* graphic = actor->GetComponent<MaterialGraphicComponent>())
        {
            Material* material = graphic->GetMaterial();
            ApplyToLayer(material->GetLayer(clip->GetLayer()), values);
        }
        Mesh3DComponent* mesh = actor->GetComponent<Mesh3DComponent>();
        if (mesh && mesh->GetFirstMesh().m_mesh.GetMaterialCount())
        {
            Material& material = mesh->GetFirstMesh().m_mesh.GetMaterial(0);
            ApplyToLayer(material.GetLayer(clip->GetLayer()), values);
        }
        SingleInstanceMesh3DComponent* single = actor->GetComponent<SingleInstanceMesh3DComponent>();
        if (single && single->GetFirstMesh().m_mesh.GetMaterialCount())
        {
            Material& material = single->GetFirstMesh().m_mesh.GetMaterial(0);
            ApplyToLayer(material.GetLayer(clip->GetLayer()), values);
        }
    }
}

void MaterialGraphicClipPlayer::ApplyToTransforms(void* values)
{
    Actor* const* i;
    MaterialGraphicClip* clip = static_cast<MaterialGraphicClip*>(m_clip);
    const Vector<Actor*>& actors = GetActors();
    for (i = actors.begin(); i != actors.end(); ++i)
    {
        Actor* actor = *i;
        if (MaterialGraphicComponent* graphic = actor->GetComponent<MaterialGraphicComponent>())
        {
            Material* material = graphic->GetMaterial();
            TextureLayer& layer = material->GetLayer(clip->GetLayer());
            if (clip->GetTransform() < layer.m_transforms.size())
                ApplyToTransform(layer.m_transforms[clip->GetTransform()], values);
        }
        Mesh3DComponent* mesh = actor->GetComponent<Mesh3DComponent>();
        if (mesh && mesh->GetFirstMesh().m_mesh.GetMaterialCount())
        {
            Material& material = mesh->GetFirstMesh().m_mesh.GetMaterial(0);
            TextureLayer& layer = material.GetLayer(clip->GetLayer());
            if (clip->GetTransform() < layer.m_transforms.size())
                ApplyToTransform(layer.m_transforms[clip->GetTransform()], values);
        }
        SingleInstanceMesh3DComponent* single = actor->GetComponent<SingleInstanceMesh3DComponent>();
        if (single && single->GetFirstMesh().m_mesh.GetMaterialCount())
        {
            Material& material = single->GetFirstMesh().m_mesh.GetMaterial(0);
            TextureLayer& layer = material.GetLayer(clip->GetLayer());
            if (clip->GetTransform() < layer.m_transforms.size())
                ApplyToTransform(layer.m_transforms[clip->GetTransform()], values);
        }
    }
}

}  // namespace engine
