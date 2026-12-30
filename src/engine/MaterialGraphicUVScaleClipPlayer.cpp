#include "MaterialGraphicUVScaleClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicUVScaleClipPlayer::GetClipId() const { return MaterialGraphicUVScaleClip::c_id; }

void MaterialGraphicUVScaleClipPlayer::Update(f64 ticks)
{
    MaterialGraphicUVScaleClip* clip = static_cast<MaterialGraphicUVScaleClip*>(m_clip);
    Values values;
    SetValues(values.m_scale, clip->GetScaleX(), clip->GetScaleY(), ticks);
    SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), ticks);
    ApplyToTransforms(&values);
}

void MaterialGraphicUVScaleClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    MaterialGraphicUVScaleClip* clip = static_cast<MaterialGraphicUVScaleClip*>(m_clip);
    Values values;
    SetValues(values.m_scale, clip->GetScaleX(), clip->GetScaleY(), 1.0f);
    SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), 0.5f);
    ApplyToTransforms(&values);
}

void MaterialGraphicUVScaleClipPlayer::ApplyToTransform(TextureTransform& transform, void* values)
{
    Values& x = *static_cast<Values*>(values);
    if (x.m_scale.m_isSet[0])
        transform.m_scale.m_x = x.m_scale.m_values[0];
    if (x.m_scale.m_isSet[1])
        transform.m_scale.m_y = x.m_scale.m_values[1];
    if (x.m_center.m_isSet[0])
        transform.m_center.m_x = x.m_center.m_values[0];
    if (x.m_center.m_isSet[1])
        transform.m_center.m_y = x.m_center.m_values[1];
}

}  // namespace engine
