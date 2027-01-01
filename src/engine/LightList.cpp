#include "LightList.h"

namespace engine {

LightList::LightList()
{
    m_unk0 = 1;
    m_unk4 = 0;
}

bbool LightList::IsReached(const Vec3& min, const Vec3& max, const Vec3& position, f32 radius)
{
    f32 squared = 0.0f;
    f32 distance = min.m_x - position.m_x;
    if (distance > 0.0f)
        squared = distance * distance;
    distance = min.m_y - position.m_y;
    if (distance > 0.0f)
    {
        f32 added = distance * distance;
        squared += added;
    }
    distance = min.m_z - position.m_z;
    if (distance > 0.0f)
    {
        f32 added = distance * distance;
        squared += added;
    }
    distance = position.m_x - max.m_x;
    if (distance > 0.0f)
        squared = distance * distance;
    distance = position.m_y - max.m_y;
    if (distance > 0.0f)
    {
        f32 added = distance * distance;
        squared += added;
    }
    distance = position.m_z - max.m_z;
    if (distance > 0.0f)
    {
        f32 added = distance * distance;
        squared += added;
    }
    return squared < radius * radius;
}

void LightList::FindLights(const Vec3& min, const Vec3& max)
{
    m_found.RemoveAll();
    for (u32 i = 0; i < m_lights.size(); ++i)
    {
        if (IsReached(min, max, m_lights[i]->m_position, m_lights[i]->m_radius))
            m_found.push_back(m_lights[i]);
    }
}

void LightList::ClearFound()
{
    m_found.RemoveAll();
}

// The last number isn't set
struct PositionVec4 : public Vec4 {
    PositionVec4(const Vec3& x)
    {
        m_x = x.m_x;
        m_y = x.m_y;
        m_z = x.m_z;
    }
};
static inline Vec4 MakePosition(const Vec3& x)
{
    return PositionVec4(x);
}

// The light is 1 at the inner radius and 0 at the outer one
static inline void GetFalloff(f32& factor, f32& offset, const f32& innerRadius, const f32& outerRadius)
{
    f32 inner = innerRadius * innerRadius;
    f32 outer = outerRadius * outerRadius;
    factor = -1.0f / (outer - inner);
    offset = -outer * factor;
}

u32 LightList::GetParameters(SmallVector<LightParameters, 1, 5>& result) const
{
    u32 count = c_maxLights;
    if (m_found.size() <= c_maxLights)
        count = m_found.size();
    result.Clear();

    LightParameters parameters;
    for (u32 i = 0; i < count; ++i)
    {
        Vec2 falloff;
        GetFalloff(falloff.m_x, falloff.m_y, GetSmaller(m_found[i]->m_innerRadius, m_found[i]->m_radius - 0.001f), m_found[i]->m_radius);
        const Light& light = *m_found[i];
        parameters.m_position = MakePosition(light.m_position);
        parameters.m_falloff = MakeVec4(falloff.m_x, falloff.m_y, 1.0f, 0.0f);
        parameters.m_color = MakeVec4(light.m_color[0], light.m_color[1], light.m_color[2], light.m_color[3]);
        result.Add(parameters, c_maxLights);
    }
    for (u32 i = count; i < c_maxLights; ++i)
    {
        parameters.m_position = MakeVec4(0.0f, 0.0f, 0.0f, 0.0f);
        parameters.m_falloff = MakeVec4(0.0f, 0.0f, 0.0f, 0.0f);
        parameters.m_color = MakeVec4(0.0f, 0.0f, 0.0f, 0.0f);
        result.Add(parameters, c_maxLights);
    }
    return count;
}

}  // namespace engine
