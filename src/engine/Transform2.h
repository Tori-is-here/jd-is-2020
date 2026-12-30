#ifndef ENGINE_TRANSFORM2_H
#define ENGINE_TRANSFORM2_H

#include "Vec.h"

namespace engine {

// The sum of the axes times the elements of x
inline Vec2 Combine(const Vec2& xAxis, const Vec2& yAxis, const Vec2& x)
{
    register FloatPair v = x.Load(), a = xAxis.Load(), b = yAxis.Load();
    register FloatPair result;
    asm
    {
        ps_muls0 result, a, v
        ps_madds1 result, b, v, result
    }
    return result;
}

// The same as Rotate and GetAngle, but these are never inlined
Vec2 GetRotated(const Vec2& x, f32 angle) NEVER_INLINE;
inline Vec2 GetRotated(const Vec2& x, f32 angle) { return Rotate(x, GetDirection(angle)); }
f32 GetDirectionAngle(const Vec2& x) NEVER_INLINE;
inline f32 GetDirectionAngle(const Vec2& x)
{
    f32 cos = Dot(Vec2::c_xAxis, x);
    f32 sin = Dot(GetNormal(Vec2::c_xAxis), x);
    return atan2(sin, cos);
}

// Scales and rotates
struct Axes2 {
    Axes2() {}
    Axes2(const Axes2& x) { *this = x; }
    Axes2(const Vec2& xAxis, const Vec2& yAxis) : m_xAxis(xAxis), m_yAxis(yAxis) {}
    Axes2(f32 xx, f32 xy, f32 yx, f32 yy) : m_xAxis(xx, xy), m_yAxis(yx, yy) {}

    void SetAngle(f32 angle) { SetDirection(GetDirection(angle)); }
    void SetDirection(const Vec2& direction)
    {
        m_xAxis = Rotate(Vec2::c_right, direction);
        m_yAxis = GetNormal(m_xAxis);
    }

    Vec2 m_xAxis;
    Vec2 m_yAxis;
};

// Scales, rotates and moves things in the plane of the picture
struct Transform2 : Axes2 {
    Transform2() : m_depth(0.0f) {}
    Transform2& operator=(const Transform2& x)
    {
        Axes2::operator=(x);
        m_position = x.m_position;
        m_depth = x.m_depth;
        return *this;
    }
    Transform2(const Vec3& position, f32 angle, const Vec2& scale) { Set(position, angle, scale); }
    Transform2(const Vec3& position, f32 angle, const Vec2& scale, bbool flip) { Set(position, angle, scale, flip); }
    Transform2(f32 xx, f32 xy, f32 yx, f32 yy, f32 x, f32 y, f32 depth) : Axes2(xx, xy, yx, yy), m_position(x, y), m_depth(depth) {}
    Transform2(const Vec2& xAxis, const Vec2& yAxis, const Vec2& position, f32 depth)
        : Axes2(xAxis, yAxis), m_position(position), m_depth(depth)
    {
    }

    static const Transform2& GetIdentity();

    void Set(const Vec3& position, f32 angle, const Vec2& scale);
    void Set(const Vec3& position, f32 angle, const Vec2& scale, bbool flip)
    {
        Vec2 direction = GetDirection(angle);
        Set(position, direction, scale, flip);
    }
    void Set(const Vec3& position, const Vec2& direction, const Vec2& scale, bbool flip);
    void SetScale(const Vec2& scale);

    Vec3 GetPosition() const { return Vec3(m_position.m_x, m_position.m_y, m_depth); }
    f32 GetAngle() const { return engine::GetAngle(Vec2(m_yAxis.m_y, -m_yAxis.m_x)); }

    Vec3 Transform(const Vec3& x) const;
    Vec3 Transform(const Vec2& x) const;
    // What x does, and then what this does
    Transform2 Transform(const Transform2& x) const;
    Vec3 InverseTransform(const Vec3& x) const;
    Vec2 InverseTransformDirection(const Vec2& x) const NEVER_INLINE;
    f32 TransformAngle(f32 angle) const;
    f32 InverseTransformAngle(f32 angle) const
    {
        Vec2 direction = GetRotated(Vec2::c_right, angle);
        return GetDirectionAngle(InverseTransformDirection(direction));
    }

    Vec2 m_position;
    f32 m_depth;
};

inline void Transform2::Set(const Vec3& position, f32 angle, const Vec2& scale)
{
    m_xAxis = Rotate(Vec2::c_right, GetDirection(angle));
    m_position = reinterpret_cast<const Vec2&>(position);
    m_yAxis = GetNormal(m_xAxis);
    m_xAxis = m_xAxis * scale.m_x;
    m_yAxis = m_yAxis * scale.m_y;
    m_depth = position.m_z;
}

inline void Transform2::Set(const Vec3& position, const Vec2& direction, const Vec2& scale, bbool flip)
{
    Vec2 xAxis = Rotate(Vec2::c_right, direction);
    m_position = reinterpret_cast<const Vec2&>(position);
    m_xAxis = xAxis;
    m_yAxis = GetNormal(m_xAxis);
    m_xAxis = m_xAxis * scale.m_x;
    m_yAxis = m_yAxis * scale.m_y;
    m_depth = position.m_z;
    if (flip)
        m_xAxis = m_xAxis * -1.0f;
}

inline void Transform2::SetScale(const Vec2& scale)
{
    Vec3 position = GetPosition();
    Vec2 yAxis(-m_xAxis.m_y, m_xAxis.m_x);
    m_position = reinterpret_cast<const Vec2&>(position);
    m_depth = position.m_z;
    m_xAxis = m_xAxis * scale.m_x;
    m_yAxis = yAxis * scale.m_y;
}

inline Vec3 Transform2::Transform(const Vec3& x) const
{
    const Vec2& v = reinterpret_cast<const Vec2&>(x);
    f32 depth = m_depth + x.m_z;
    Vec2 result = m_position + Combine(m_xAxis, m_yAxis, v);
    return Vec3(result.m_x, result.m_y, depth);
}

inline Vec3 Transform2::Transform(const Vec2& x) const
{
    Vec2 result = m_position + Combine(m_xAxis, m_yAxis, x);
    return Vec3(result.m_x, result.m_y, m_depth);
}

inline Transform2 Transform2::Transform(const Transform2& x) const
{
    Vec2 xAxis(m_xAxis.m_x * x.m_xAxis.m_x + m_yAxis.m_x * x.m_xAxis.m_y, m_xAxis.m_y * x.m_xAxis.m_x + m_yAxis.m_y * x.m_xAxis.m_y);
    Vec2 yAxis(m_xAxis.m_x * x.m_yAxis.m_x + m_yAxis.m_x * x.m_yAxis.m_y, m_xAxis.m_y * x.m_yAxis.m_x + m_yAxis.m_y * x.m_yAxis.m_y);
    return Transform2(xAxis, yAxis, m_position + Combine(m_xAxis, m_yAxis, x.m_position), m_depth + x.m_depth);
}

inline Vec3 Transform2::InverseTransform(const Vec3& x) const
{
    Vec2 v = SubtractEach(reinterpret_cast<const Vec2&>(x), m_position);
    f32 xSquared = GetSquaredLength(m_xAxis);
    f32 ySquared = GetSquaredLength(m_yAxis);
    f32 b = Dot(v, m_yAxis) / ySquared;
    f32 a = Dot(v, m_xAxis) / xSquared;
    Vec2 result(a, b);
    return Vec3(result.m_x, result.m_y, x.m_z - m_depth);
}

inline Vec2 Transform2::InverseTransformDirection(const Vec2& x) const
{
    f32 xLength = Sqrt(GetSquaredLength(m_xAxis));
    f32 yLength = Sqrt(GetSquaredLength(m_yAxis));
    return Vec2(Dot(x, m_xAxis) / xLength, Dot(x, m_yAxis) / yLength);
}

inline f32 Transform2::TransformAngle(f32 angle) const
{
    Vec2 direction = Rotate(Vec2::c_right, angle);
    Vec2 xAxis(m_xAxis), yAxis(m_yAxis);
    xAxis.Normalize();
    yAxis.Normalize();
    return engine::GetAngle(Combine(xAxis, yAxis, direction));
}

}  // namespace engine

#endif  // ENGINE_TRANSFORM2_H
