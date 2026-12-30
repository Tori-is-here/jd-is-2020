#include "MaterialGraphicUVRotationClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicUVRotationClipPlayer::GetClipId() const { return MaterialGraphicUVRotationClip::c_id; }

void MaterialGraphicUVRotationClipPlayer::Update(f64 ticks)
{
    MaterialGraphicUVRotationClip* clip = static_cast<MaterialGraphicUVRotationClip*>(m_clip);
    Values values;
    SetValues(values.m_angle, clip->GetAngle(), ticks);
    SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), ticks);
    ApplyToTransforms(&values);
}

void MaterialGraphicUVRotationClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    MaterialGraphicUVRotationClip* clip = static_cast<MaterialGraphicUVRotationClip*>(m_clip);
    Values values;
    SetValues(values.m_angle, clip->GetAngle(), 0.0f);
    SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), 0.5f);
    ApplyToTransforms(&values);
}

void MaterialGraphicUVRotationClipPlayer::ApplyToTransform(TextureTransform& transform, void* values)
{
    Values& x = *static_cast<Values*>(values);
    if (x.m_angle.m_isSet[0])
        transform.m_angle = x.m_angle.m_values[0];
    transform.m_rotates = 0;
    if (x.m_center.m_isSet[0])
        transform.m_rotationCenter.m_x = x.m_center.m_values[0];
    if (x.m_center.m_isSet[1])
        transform.m_rotationCenter.m_y = x.m_center.m_values[1];
}

}  // namespace engine
