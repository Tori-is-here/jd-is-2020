#ifndef ENGINE_FOG_BOX_H
#define ENGINE_FOG_BOX_H

#include "Aabb.h"
#include "Color.h"

namespace engine {

// Fog in a rectangle. Its color changes with the depth, and it fades out
// towards the sides
class FogBox {
public:
    FogBox(Aabb bounds, Color nearColor, Color farColor, Vec2 border, f32 near, f32 far, bbool unk40, f32 unk44)
    {
        m_bounds = bounds;
        m_border = border;
        m_near = near;
        m_nearColor = nearColor;
        m_far = far;
        m_farColor = farColor;
        m_unk40 = unk40;
        m_unk44 = unk44;
        Update();
    }

    // Calculates what depends on the settings
    void Update()
    {
        Vec2 one(1.0f, 1.0f);
        Vec2 zero(0.0f, 0.0f);
        m_innerSize = Vec2(m_bounds.GetWidth() * 0.5f, m_bounds.GetHeight() * 0.5f) - m_border;
        m_borderScale = zero;
        if (!IsNearlyEqual(m_border, zero, 0.0f))
            m_borderScale = one / m_border;
        m_depthScale = 1.0f / (m_far - m_near);
        Vec2 scale;
        Vec2 size(m_bounds.GetWidth(), m_bounds.GetHeight());
        if (0.0f != size.m_x && 0.0f != size.m_y)
        {
            Vec2 border(m_border.m_x, m_border.m_y);
            const Vec2& one = Vec2::c_one;
            const Vec2& zero = Vec2::c_zero;
            scale = (size - border * 2.0f) / size;
            scale = GetAbsolute(scale);
            SetMin(scale, scale, one);
            SetMax(scale, scale, zero);
        }
        else
            scale = Vec2::c_one;
        m_innerBounds = m_bounds;
        m_innerBounds.ScaleAroundCenter(scale);
    }

private:
    Aabb m_bounds;
    Vec2 m_border;
    f32 m_near;
    Color m_nearColor;
    f32 m_far;
    Color m_farColor;
    bbool m_unk40;
    f32 m_unk44;
    Aabb m_innerBounds;
    Vec2 m_innerSize;  // half of it
    Vec2 m_borderScale;
    f32 m_depthScale;
};

}  // namespace engine

#endif  // ENGINE_FOG_BOX_H
