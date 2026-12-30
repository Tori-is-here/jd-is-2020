#include "MaterialGraphicUVTranslationClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicUVTranslationClipPlayer::GetClipId() const { return MaterialGraphicUVTranslationClip::c_id; }

void MaterialGraphicUVTranslationClipPlayer::Update(f64 ticks)
{
    MaterialGraphicUVTranslationClip* clip = static_cast<MaterialGraphicUVTranslationClip*>(m_clip);
    CurveValues<2> values;
    SetValues(values, clip->GetX(), clip->GetY(), ticks);
    ApplyToTransforms(&values);
}

void MaterialGraphicUVTranslationClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    MaterialGraphicUVTranslationClip* clip = static_cast<MaterialGraphicUVTranslationClip*>(m_clip);
    CurveValues<2> values;
    SetValues(values, clip->GetX(), clip->GetY(), 0.0f);
    ApplyToTransforms(&values);
}

void MaterialGraphicUVTranslationClipPlayer::ApplyToTransform(TextureTransform& transform, void* values)
{
    CurveValues<2>& position = *static_cast<CurveValues<2>*>(values);
    if (position.m_isSet[0])
        transform.m_position.m_x = position.m_values[0];
    if (position.m_isSet[1])
        transform.m_position.m_y = position.m_values[1];
    transform.m_movesX = 0;
    transform.m_movesY = 0;
}

}  // namespace engine
