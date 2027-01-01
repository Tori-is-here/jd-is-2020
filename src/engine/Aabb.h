#ifndef ENGINE_AABB_H
#define ENGINE_AABB_H

#include "Vec.h"

#include <float.h>

namespace engine {

class Serializer;

// The same as !=, but compiled in another way
inline bbool Differ(const Vec2& a, const Vec2& b)
{
    bbool changed = 1;
    if (a.m_x == b.m_x && a.m_y == b.m_y)
        changed = 0;
    return changed;
}

// A rectangle whose sides are parallel to the axes
class Aabb {
public:
    Aabb() : m_min(Vec2::c_zero), m_max(Vec2::c_zero) {}
    Aabb(const Vec2& a, const Vec2& b) : m_min(a), m_max(b) {}
    explicit Aabb(const Vec2& position) : m_min(position), m_max(position) {}

    // The rectangle with these corners after they were scaled and moved
    Aabb(const Vec2& a, const Vec2& b, const Vec2& scale, const Vec2& position)
    {
        FloatPair x = a.Load(), size = scale.Load(), y = b.Load();
        x = Multiply2(x, size);
        FloatPair move = position.Load();
        y = Multiply2(y, size);
        FloatPair difference = Subtract(y, x);
        m_min = Vec2(engine::Add(Select(difference, x, y), move));
        m_max = Vec2(engine::Add(Select(difference, y, x), move));
    }

    const Vec2& GetMin() const { return m_min; }
    const Vec2& GetMax() const { return m_max; }
    void SetMin(const Vec2& x) { m_min = x; }
    void SetMax(const Vec2& x) { m_max = x; }
    // Only this point is in it
    void SetPoint(const Vec2& x)
    {
        m_min = x;
        m_max = x;
    }
    void SetLeft(f32 x) { m_min.m_x = x; }
    void SetRight(f32 x) { m_max.m_x = x; }
    void SetBottom(f32 x) { m_min.m_y = x; }
    void SetTop(f32 x) { m_max.m_y = x; }
    // Whether they have a part in common
    bbool Intersects(const Aabb& x) const
    {
        if (m_min.m_x > x.m_max.m_x || m_min.m_y > x.m_max.m_y || m_max.m_x < x.m_min.m_x || m_max.m_y < x.m_min.m_y)
            return 0;
        return 1;
    }
    // Puts the center at 0
    void SetSize(const Vec2& half)
    {
        m_max = half;
        m_min.Store(Negate(half.Load()));
    }
    f32 GetWidth() const { return m_max.m_x - m_min.m_x; }
    f32 GetHeight() const { return m_max.m_y - m_min.m_y; }
    bbool IsValid() const { return m_min.m_x <= m_max.m_x && m_min.m_y <= m_max.m_y; }
    bbool operator!=(const Aabb& x) const
    {
        bbool result = 1;
        if (!Differ(m_min, x.m_min) && !Differ(m_max, x.m_max))
            result = 0;
        return result;
    }
    bbool operator==(const Aabb& x) const { return !(*this != x); }
    bbool IsEmpty() const { return m_min == Vec2::c_zero && m_max == Vec2::c_zero; }
    // The same as IsEmpty, but compiled in another way
    bbool IsZero() const
    {
        return m_min.m_x == Vec2::c_zero.m_x && m_min.m_y == Vec2::c_zero.m_y && m_max.m_x == Vec2::c_zero.m_x
            && m_max.m_y == Vec2::c_zero.m_y;
    }
    // Makes it smaller than anything that is added to it
    void SetEmpty()
    {
        m_min.m_x = m_min.m_y = FLT_MAX;
        m_max.m_x = m_max.m_y = -FLT_MAX;
    }
    void Scale(const Vec2& x)
    {
        m_min = m_min * x;
        m_max = m_max * x;
        Set(m_min, m_max);
    }
    // The same as Scale, but compiled in another way
    void Stretch(const Vec2& x)
    {
        m_min *= x;
        m_max *= x;
        Sort();
    }
    void ScaleAroundCenter(const Vec2& x)
    {
        FloatPair min = m_min.Load();
        FloatPair max = m_max.Load();
        FloatPair size = Subtract(max, min);
        FloatPair center = engine::Add(min, max);
        FloatPair half = Multiply(size, 0.5f);
        center = Multiply(center, 0.5f);
        FloatPair low = Subtract(Vec2::c_zero.Load(), half);
        m_min.Store(low);
        FloatPair scale = x.Load();
        low = Multiply2(low, scale);
        FloatPair high = engine::Add(Vec2::c_zero.Load(), half);
        high = Multiply2(high, scale);
        FloatPair difference = Subtract(high, low);
        min = Select(difference, low, high);
        max = Select(difference, high, low);
        half = Multiply(Subtract(max, min), 0.5f);
        m_min.Store(Subtract(center, half));
        m_max.Store(engine::Add(center, half));
    }
    // The same as Add, but compiled in another way
    void Include(const Vec2& x)
    {
        FloatPair p = x.Load(), min = m_min.Load(), max = m_max.Load();
        FloatPair low = Select(Subtract(p, min), min, p);
        FloatPair high = Select(Subtract(p, max), p, max);
        m_min.Store(low);
        m_max.Store(high);
    }
    // From two corners that are opposite to each other
    void SetCorners(FloatPair a, FloatPair b)
    {
        m_min.Store(Select(Subtract(a, b), b, a));
        m_max.Store(Select(Subtract(a, b), a, b));
    }
    // The rectangle around four points
    void SetPoints(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d)
    {
        FloatPair p = a.Load(), q = b.Load();
        FloatPair low = Select(Subtract(q, p), p, q);
        FloatPair high = Select(Subtract(q, p), q, p);
        FloatPair r = c.Load();
        low = Select(Subtract(r, low), low, r);
        high = Select(Subtract(r, high), r, high);
        FloatPair s = d.Load();
        m_min.Store(Select(Subtract(s, low), low, s));
        m_max.Store(Select(Subtract(s, high), s, high));
    }
    // The same, from points that are in registers
    void SetPoints(FloatPair a, FloatPair b, FloatPair c, FloatPair d)
    {
        FloatPair low = Select(Subtract(b, a), a, b);
        FloatPair high = Select(Subtract(b, a), b, a);
        low = Select(Subtract(c, low), low, c);
        high = Select(Subtract(c, high), c, high);
        m_min.Store(Select(Subtract(d, low), low, d));
        m_max.Store(Select(Subtract(d, high), d, high));
    }
    Vec2 GetCenter() const { return Multiply(engine::Add(m_min.Load(), m_max.Load()), 0.5f); }
    // Swaps the sides that are in the wrong order
    void Sort()
    {
        FloatPair high = m_max.Load();
        FloatPair low = m_min.Load();
        FloatPair difference = Subtract(high, low);
        m_min.Store(Select(difference, low, high));
        m_max.Store(Select(difference, m_max.Load(), low));
    }
    void Set(const Vec2& p, const Vec2& q)
    {
        Vec2 difference = q - p;
        FloatPair d = difference.Load();
        FloatPair low = Select(d, p.Load(), q.Load());
        FloatPair high = Select(d, q.Load(), p.Load());
        m_min.Store(low);
        m_max.Store(high);
    }
    void Move(const Vec2& x)
    {
        m_min = m_min + x;
        m_max = m_max + x;
    }
    void Add(const Aabb& x)
    {
        ExtendMin(m_min, x.m_min);
        ExtendMax(m_max, x.m_max);
    }
    void Add(const Vec2& x)
    {
        ExtendMin(m_min, x);
        ExtendMax(m_max, x);
    }

    // Moves all sides out
    void Extend(const Vec2& size)
    {
        FloatPair amount = size.Load();
        FloatPair min = m_min.Load();
        FloatPair max = m_max.Load();
        FloatPair low = Subtract(min, amount);
        FloatPair right = Select(Subtract(low, max), low, max);
        FloatPair left = Select(Subtract(low, min), min, low);
        FloatPair high = engine::Add(right, amount);
        m_min.Store(Select(Subtract(high, left), left, high));
        m_max.Store(Select(Subtract(high, right), high, right));
    }

    // The same as Add, but compiled in another way
    void AddPoint(const Vec2& x)
    {
        IncludeMin(m_min, x);
        IncludeMax(m_max, x);
    }

    void Grow(const Aabb& x)
    {
        if (IsValid())
            Add(x);
        else
            *this = x;
    }
    // Swaps the left and the right side
    void Flip(f32 axis)
    {
        f32 min = m_min.m_x;
        m_min.m_x = axis - (m_max.m_x - axis);
        m_max.m_x = axis - (min - axis);
    }
    void Flip()
    {
        f32 axis = 0.0f;
        f32 min = m_min.m_x;
        m_min.m_x = axis - (m_max.m_x - axis);
        m_max.m_x = axis - (min - axis);
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    // The rectangle around this one after a rotation
    void Rotate(const Vec2& center, f32 angle);
    void Rotate(f32 angle);
    void RotateAroundCenter(f32 angle) { Rotate(GetCenter(), angle); }

private:
    Vec2 m_min;
    Vec2 m_max;
};

// The same with a depth
class Box {
public:
    Box() : m_min(Vec3()), m_max(Vec3()) {}
    Box(const Vec3& min, const Vec3& max) : m_min(min), m_max(max) {}
    Box(const Aabb& x, f32 depth) : m_min(x.GetMin().m_x, x.GetMin().m_y, depth), m_max(x.GetMax().m_x, x.GetMax().m_y, depth) {}

    const Vec3& GetMin() const { return m_min; }
    const Vec3& GetMax() const { return m_max; }

    void Add(const Box& x)
    {
        SetMin(x.m_min);
        SetMax(x.m_max);
    }
    // Nothing is in it
    void SetEmpty()
    {
        m_min.m_x = m_min.m_y = m_min.m_z = 3.4028235e38f;
        m_max.m_x = m_max.m_y = m_max.m_z = -3.4028235e38f;
    }
    void Include(const Vec3& x)
    {
        IncludeInMin(x);
        IncludeInMax(x);
    }
    void IncludeInMin(const Vec3& x)
    {
        Vec3 difference(x.m_x - m_min.m_x, x.m_y - m_min.m_y, x.m_z - m_min.m_z);
        m_min.m_x = Select(difference.m_x, m_min.m_x, x.m_x);
        m_min.m_y = Select(difference.m_y, m_min.m_y, x.m_y);
        m_min.m_z = Select(difference.m_z, m_min.m_z, x.m_z);
    }
    void IncludeInMax(const Vec3& x)
    {
        Vec3 difference(x.m_x - m_max.m_x, x.m_y - m_max.m_y, x.m_z - m_max.m_z);
        m_max.m_x = Select(difference.m_x, x.m_x, m_max.m_x);
        m_max.m_y = Select(difference.m_y, x.m_y, m_max.m_y);
        m_max.m_z = Select(difference.m_z, x.m_z, m_max.m_z);
    }
    void SetMin(const Vec3& x)
    {
        Vec3 difference(m_min.m_x - x.m_x, m_min.m_y - x.m_y, m_min.m_z - x.m_z);
        m_min.m_x = Select(difference.m_x, x.m_x, m_min.m_x);
        m_min.m_y = Select(difference.m_y, x.m_y, m_min.m_y);
        m_min.m_z = Select(difference.m_z, x.m_z, m_min.m_z);
    }
    void SetMax(const Vec3& x)
    {
        Vec3 difference(m_max.m_x - x.m_x, m_max.m_y - x.m_y, m_max.m_z - x.m_z);
        m_max.m_x = Select(difference.m_x, m_max.m_x, x.m_x);
        m_max.m_y = Select(difference.m_y, m_max.m_y, x.m_y);
        m_max.m_z = Select(difference.m_z, m_max.m_z, x.m_z);
    }

private:
    Vec3 m_min;
    Vec3 m_max;
};

}  // namespace engine

#endif  // ENGINE_AABB_H
