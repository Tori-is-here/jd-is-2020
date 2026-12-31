#include "MaterialGraphicDiffuseAlphaClip.h"

#include "Material.h"

namespace engine {

u32 MaterialGraphicDiffuseAlphaClipPlayer::GetClipId() const { return MaterialGraphicDiffuseAlphaClip::c_id; }

void MaterialGraphicDiffuseAlphaClipPlayer::Update(f64 ticks)
{
    MaterialGraphicDiffuseAlphaClip* clip = static_cast<MaterialGraphicDiffuseAlphaClip*>(m_clip);
    CurveValues<1> values;
    SetValues(values, clip->GetAlpha(), ticks);
    if (values.m_isSet[0])
    {
        Color color;
        color.SetAlpha(values.m_values[0]);
        ApplyToLayers(&color);
    }
}

void MaterialGraphicDiffuseAlphaClipPlayer::OnSeek()
{
    ClipPlayer::OnSeek();
    Color color;
    color = Color::White();
    ApplyToLayers(&color);
}

void MaterialGraphicDiffuseAlphaClipPlayer::ApplyToLayer(TextureLayer& layer, void* values)
{
    layer.m_color.m_a = static_cast<Color*>(values)->m_a;
}

}  // namespace engine

// The constructor is inlined in ClipPlayerPool.cpp, but not in the functions that
// the compiler adds here
#pragma inline_depth(0)
