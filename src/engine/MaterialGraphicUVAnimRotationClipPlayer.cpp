#include "MaterialGraphicUVAnimRotationClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicUVAnimRotationClipPlayer::GetClipId() const { return MaterialGraphicUVAnimRotationClip::c_id; }

void MaterialGraphicUVAnimRotationClipPlayer::Update(f64 ticks)
{
    MaterialGraphicUVAnimRotationClip* clip = static_cast<MaterialGraphicUVAnimRotationClip*>(m_clip);
    if (IsActive())
    {
        Values values;
        SetValues(values.m_angle, clip->GetAngle(), ticks);
        SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), ticks);
        values.m_rotates = 1;
        ApplyToTransforms(&values);
    }
}

void MaterialGraphicUVAnimRotationClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    MaterialGraphicUVAnimRotationClip* clip = static_cast<MaterialGraphicUVAnimRotationClip*>(m_clip);
    Values values;
    SetValues(values.m_angle, clip->GetAngle(), 0.0f);
    SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), 0.5f);
    values.m_rotates = 0;
    ApplyToTransforms(&values);
}

void MaterialGraphicUVAnimRotationClipPlayer::Stop()
{
    MaterialGraphicUVAnimRotationClip* clip = static_cast<MaterialGraphicUVAnimRotationClip*>(m_clip);
    Values values;
    SetValues(values.m_angle, clip->GetAngle(), 0.0f);
    SetValues(values.m_center, clip->GetCenterX(), clip->GetCenterY(), 0.5f);
    values.m_rotates = 0;
    ApplyToTransforms(&values);
}

void MaterialGraphicUVAnimRotationClipPlayer::ApplyToTransform(TextureTransform& transform, void* values)
{
    Values& x = *static_cast<Values*>(values);
    if (x.m_angle.m_isSet[0])
        transform.m_angle = x.m_angle.m_values[0];
    transform.m_rotates = x.m_rotates;
    if (x.m_center.m_isSet[0])
        transform.m_rotationCenter.m_x = x.m_center.m_values[0];
    if (x.m_center.m_isSet[1])
        transform.m_rotationCenter.m_y = x.m_center.m_values[1];
}

}  // namespace engine
