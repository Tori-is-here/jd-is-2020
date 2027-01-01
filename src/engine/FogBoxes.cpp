#include "Engine.h"
#include "FloatMath.h"
#include "GfxAdapter.h"

namespace engine {

FogBoxes::FogBoxes()
{
    m_unk0 = 1;
    m_unk4 = 1;
    m_current = FogBox(Aabb(Vec2(0.0f, 0.0f), Vec2(1.0f, 1.0f)), Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.0f, 0.0f, 0.0f, 0.0f),
                       Vec2(0.0f, 0.0f), 0.0f, 1.0f, 0, 0.0f);
}

void FogBoxes::AddFogBox(const FogBox& x) { m_boxes.Add(x); }

#pragma push
#pragma inline_depth(1)
void FogBoxes::RemoveFogBoxes() { m_boxes.RemoveAll(); }

template <>
void ConstructElements(FogBox* data, u32 first, u32 last)
{
    FogBox* p = data + first;
    FogBox* end = data + last;
    for (; p < end; ++p)
        new (p) FogBox;
}

void FogBoxes::Unk25071C() { RemoveFogBoxes(); }
#pragma pop

void FogBoxes::GetShaderValues(f32 density, f32 angle, f32 depth, Vector<FogBoxVertexValues>& vertexValues,
                               Vector<FogBoxPixelValues>& pixelValues, Vector<u32>& indices) const
{
    u32 count = m_indices.GetSize();
    if (count > c_maxDrawnCount)
        count = c_maxDrawnCount;
    f32 z = View::s_current->m_camera->GetPosition().m_z - View::s_current->m_camera->m_unkE0;
    vertexValues.clear();
    pixelValues.clear();
    indices.clear();
    for (u32 i = 0; i < count; ++i)
    {
        const FogBox& box = m_boxes[m_indices[i]];
        if (!box.IsHidden(angle))
        {
            f32 nearDensity = Min(1.0f, Max(density * box.GetNearColor().m_a, 0.0f));
            f32 farDensity = Min(1.0f, Max(density * box.GetFarColor().m_a, 0.0f));
            f32 position = Clamp((box.GetFar() - depth) * box.GetDepthScale(), 0.0f, 1.0f);
            Color color;
            color = box.GetFarColor() + (box.GetNearColor() - box.GetFarColor()) * position;
            vertexValues.push_new();
            FogBoxVertexValues& vertex = vertexValues.back();
            pixelValues.push_new();
            FogBoxPixelValues& pixel = pixelValues.back();
            pixel.m_size.Set(box.GetBorderScale().m_x, box.GetBorderScale().m_y, box.GetInnerSize().m_x, box.GetInnerSize().m_y);
            pixel.m_color.Set(color.m_r, color.m_g, color.m_b, color.m_a);
            vertex.m_center.Set(box.GetBounds().GetCenter().m_x, box.GetBounds().GetCenter().m_y, 0.0f, 0.0f);
            vertex.m_depth.Set(z, box.GetFar(), box.GetDepthScale(), 1.0f);
            vertex.m_density.Set(nearDensity, farDensity, 1.0f, 1.0f);
            indices.push_back(i);
        }
    }
}

}  // namespace engine
