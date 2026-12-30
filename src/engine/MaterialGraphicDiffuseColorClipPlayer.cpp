#include "MaterialGraphicDiffuseColorClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicDiffuseColorClipPlayer::GetClipId() const { return MaterialGraphicDiffuseColorClip::c_id; }

void MaterialGraphicDiffuseColorClipPlayer::Update(f64 ticks)
{
    MaterialGraphicDiffuseColorClip* clip = static_cast<MaterialGraphicDiffuseColorClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetRed(), clip->GetGreen(), clip->GetBlue(), ticks);
    ApplyToLayers(&values);
}

void MaterialGraphicDiffuseColorClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    MaterialGraphicDiffuseColorClip* clip = static_cast<MaterialGraphicDiffuseColorClip*>(m_clip);
    CurveValues<3> values;
    SetValues(values, clip->GetRed(), clip->GetGreen(), clip->GetBlue(), 1.0f);
    ApplyToLayers(&values);
}

void MaterialGraphicDiffuseColorClipPlayer::ApplyToLayer(TextureLayer& layer, void* values)
{
    CurveValues<3>& color = *static_cast<CurveValues<3>*>(values);
    if (color.m_isSet[0])
        layer.m_color.m_r = color.m_values[0];
    if (color.m_isSet[1])
        layer.m_color.m_g = color.m_values[1];
    if (color.m_isSet[2])
        layer.m_color.m_b = color.m_values[2];
}

}  // namespace engine
