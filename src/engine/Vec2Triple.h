#ifndef ENGINE_VEC2_TRIPLE_H
#define ENGINE_VEC2_TRIPLE_H

#include "Transform2.h"
#include "Vec.h"

namespace engine {

class Serializer;

// The real names of these are not known
// The same as Combine, but compiled in another way
inline Vec2 CombineAxes(const Vec2& xAxis, const Vec2& yAxis, const Vec2& x)
{
    register const f32* from = &x.m_x;
    register const f32* px = &xAxis.m_x;
    register const f32* py = &yAxis.m_x;
    register FloatPair v, a, result, b;
    asm
    {
        psq_l v, 0(from), 0, 0
        psq_l a, 0(px), 0, 0
        psq_l b, 0(py), 0, 0
        ps_muls0 result, a, v
        ps_madds1 result, b, v, result
    }
    return result;
}

// Scales and rotates. The same as Axes2, but it can be saved
struct Vec2Pair {
    static const char* GetTypeName() { return NULL; }
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    Vec2 Transform(const Vec2& x) const NEVER_INLINE;
    Vec2 InverseTransform(const Vec2& x) const NEVER_INLINE;
    Vec2 GetScale() const { return InverseTransform(Transform(Vec2::c_one)); }
    f32 GetAngle() const { return engine::GetAngle(Vec2(m_yAxis.m_y, -m_yAxis.m_x)); }

    void Scale(const Vec2& scale)
    {
        m_xAxis = m_xAxis * scale.m_x;
        m_yAxis = m_yAxis * scale.m_y;
    }

    Vec2 m_xAxis;
    Vec2 m_yAxis;
};

// The same with a position, without a depth
struct Vec2Triple {
    Vec2Triple() {}
    Vec2Triple(const Vec2& position, f32 angle, const Vec2& scale, bbool flip)
    {
        Vec2 direction = GetDirection(angle);
        Set(position, direction, scale, flip);
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    void Set(const Vec2& position, const Vec2& direction, const Vec2& scale, bbool flip)
    {
        Vec2 xAxis = Rotate(Vec2::c_right, direction);
        m_position = position;
        m_axes.m_xAxis = xAxis;
        m_axes.m_yAxis = GetNormal(m_axes.m_xAxis);
        m_axes.Scale(scale);
        if (flip)
            m_axes.m_xAxis = m_axes.m_xAxis * -1.0f;
    }

    void Reset()
    {
        m_axes.m_xAxis.m_x = 1.0f;
        m_axes.m_xAxis.m_y = 0.0f;
        m_axes.m_yAxis.m_x = 0.0f;
        m_axes.m_yAxis.m_y = 1.0f;
        m_position.m_x = 0.0f;
        m_position.m_y = 0.0f;
    }

    Vec2 Transform(const Vec2& x) const { return m_position + CombineAxes(m_axes.m_xAxis, m_axes.m_yAxis, x); }

    Vec2Pair m_axes;
    Vec2 m_position;
};

inline Vec2 Vec2Pair::Transform(const Vec2& x) const { return CombineAxes(m_xAxis, m_yAxis, x); }

inline Vec2 Vec2Pair::InverseTransform(const Vec2& x) const
{
    f32 xLength = Sqrt(GetSquaredLength(m_xAxis));
    f32 yLength = Sqrt(GetSquaredLength(m_yAxis));
    return Vec2(Dot(x, m_xAxis) / xLength, Dot(x, m_yAxis) / yLength);
}

}  // namespace engine

#endif  // ENGINE_VEC2_TRIPLE_H
