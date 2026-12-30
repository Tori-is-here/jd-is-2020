#include "MaterialGraphicEnableLayerClip.h"

#include "Actor.h"
#include "Material.h"
#include "MaterialGraphicComponent.h"

namespace engine {

u32 MaterialGraphicEnableLayerClipPlayer::GetClipId() const { return MaterialGraphicEnableLayerClip::c_id; }

void MaterialGraphicEnableLayerClipPlayer::Update(f64 ticks)
{
    bbool isUsed = static_cast<MaterialGraphicEnableLayerClip*>(m_clip)->IsLayerUsed();
    ApplyToLayers(&isUsed);
}

void MaterialGraphicEnableLayerClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    Restore();
}

void MaterialGraphicEnableLayerClipPlayer::ApplyToLayer(TextureLayer& layer, void* values)
{
    layer.m_isUsed = *static_cast<bbool*>(values);
}

// Only does something for one of the three components
void MaterialGraphicEnableLayerClipPlayer::Restore()
{
    Actor* const* i;
    MaterialGraphicEnableLayerClip* clip = static_cast<MaterialGraphicEnableLayerClip*>(m_clip);
    const Vector<Actor*>& actors = GetActors();
    for (i = actors.begin(); i != actors.end(); ++i)
    {
        if (MaterialGraphicComponent* graphic = (*i)->GetComponent<MaterialGraphicComponent>())
        {
            Material* material = graphic->GetMaterial();
            TextureLayer& layer = material->GetLayer(clip->GetLayer());
            layer.m_isUsed = layer.m_isUsedByDefault;
        }
    }
}

}  // namespace engine
