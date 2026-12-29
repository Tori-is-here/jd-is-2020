#include "Aabb.h"

#include "Serializer.h"

namespace engine {

void Aabb::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void Aabb::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_min);
    serializer.SerializeVec2(NULL, m_max);
}

// x of the first and y of the second
static inline Vec2 Merge(const Vec2& x, const Vec2& y)
{
    register FloatPair a = x.Load(), b = y.Load();
    register FloatPair result;
    asm { ps_merge01 result, a, b }
    return result;
}

static inline Vec2 Min(const Vec2& x, const Vec2& y)
{
    register FloatPair a = x.Load(), b = y.Load();
    register FloatPair result;
    asm
    {
        ps_sub result, a, b
        ps_sel result, result, b, a
    }
    return result;
}

static inline Vec2 Max(const Vec2& x, const Vec2& y)
{
    register FloatPair a = x.Load(), b = y.Load();
    register FloatPair result;
    asm
    {
        ps_sub result, a, b
        ps_sel result, result, a, b
    }
    return result;
}

// The direction is that of the x axis after the rotation
static inline Vec2 Rotate(const Vec2& x, const Vec2& direction)
{
    register FloatPair a = x.Load(), d = direction.Load();
    register FloatPair result, normal;
    asm
    {
        ps_muls0 result, d, a
        ps_neg normal, d
        ps_merge10 normal, normal, d
        ps_madds1 result, normal, a, result
    }
    return result;
}

static inline Vec2 Rotate(const Vec2& x, const Vec2& center, const Vec2& direction)
{
    register FloatPair a = x.Load(), c = center.Load(), d = direction.Load();
    register FloatPair result, normal, swapped;
    asm
    {
        ps_sub a, a, c
        ps_neg normal, d
        ps_merge10 swapped, a, a
        ps_merge11 normal, normal, d
        ps_madd result, swapped, normal, c
        ps_madds0 result, a, d, result
    }
    return result;
}

void Aabb::Rotate(const Vec2& center, f32 angle)
{
    Vec2 direction = GetDirection(angle);
    Vec2 min = m_min;
    Vec2 max = m_max;
    Vec2 b = engine::Rotate(Merge(min, max), center, direction);
    Vec2 a = engine::Rotate(Merge(max, min), center, direction);
    Vec2 newMin = Min(a, b);
    Vec2 newMax = Max(a, b);
    min = engine::Rotate(min, center, direction);
    newMin = Min(min, newMin);
    newMax = Max(min, newMax);
    max = engine::Rotate(max, center, direction);
    newMin = Min(max, newMin);
    newMax = Max(max, newMax);
    m_min = newMin;
    m_max = newMax;
}

void Aabb::Rotate(f32 angle)
{
    Vec2 direction = GetDirection(angle);
    Vec2 min = m_min;
    Vec2 max = m_max;
    Vec2 b = engine::Rotate(Merge(min, max), direction);
    Vec2 a = engine::Rotate(Merge(max, min), direction);
    Vec2 newMin = Min(a, b);
    Vec2 newMax = Max(a, b);
    min = engine::Rotate(min, direction);
    newMin = Min(min, newMin);
    newMax = Max(min, newMax);
    max = engine::Rotate(max, direction);
    newMin = Min(max, newMin);
    newMax = Max(max, newMax);
    m_min = newMin;
    m_max = newMax;
}

}  // namespace engine
