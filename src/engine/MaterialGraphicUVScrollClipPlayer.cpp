#include "MaterialGraphicUVScrollClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicUVScrollClipPlayer::GetClipId() const { return MaterialGraphicUVScrollClip::c_id; }

void MaterialGraphicUVScrollClipPlayer::Update(f64 ticks)
{
    MaterialGraphicUVScrollClip* clip = static_cast<MaterialGraphicUVScrollClip*>(m_clip);
    if (IsActive())
    {
        Values values;
        SetValues(values.m_speed, clip->GetSpeedX(), clip->GetSpeedY(), ticks);
        values.m_moves = 1;
        ApplyToTransforms(&values);
    }
}

void MaterialGraphicUVScrollClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    MaterialGraphicUVScrollClip* clip = static_cast<MaterialGraphicUVScrollClip*>(m_clip);
    Values values;
    SetValues(values.m_speed, clip->GetSpeedX(), clip->GetSpeedY(), 0.0f);
    values.m_moves = 0;
    ApplyToTransforms(&values);
}

void MaterialGraphicUVScrollClipPlayer::Stop()
{
    MaterialGraphicUVScrollClip* clip = static_cast<MaterialGraphicUVScrollClip*>(m_clip);
    Values values;
    SetValues(values.m_speed, clip->GetSpeedX(), clip->GetSpeedY(), 0.0f);
    values.m_moves = 0;
    ApplyToTransforms(&values);
}

void MaterialGraphicUVScrollClipPlayer::ApplyToTransform(TextureTransform& transform, void* values)
{
    Values& x = *static_cast<Values*>(values);
    if (x.m_speed.m_isSet[0])
        transform.m_position.m_x = x.m_speed.m_values[0];
    if (x.m_speed.m_isSet[1])
        transform.m_position.m_y = x.m_speed.m_values[1];
    transform.m_movesX = x.m_moves;
    transform.m_movesY = x.m_moves;
}

}  // namespace engine
