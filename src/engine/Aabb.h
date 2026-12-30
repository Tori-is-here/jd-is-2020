#ifndef ENGINE_AABB_H
#define ENGINE_AABB_H

#include "Vec.h"

namespace engine {

class Serializer;

// A rectangle whose sides are parallel to the axes
class Aabb {
public:
    Aabb() {}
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
    void Scale(const Vec2& x)
    {
        m_min = m_min * x;
        Set(m_min, m_max * x);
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
        m_min = engine::GetMin(m_min, x.m_min);
        m_max = engine::GetMax(m_max, x.m_max);
    }

    static const char* GetTypeName();
    void Serialize(Serializer& serializer, u32 flags);
    void SerializeMembers(Serializer& serializer, u32 flags);

    // The rectangle around this one after a rotation
    void Rotate(const Vec2& center, f32 angle);
    void Rotate(f32 angle);

private:
    Vec2 m_min;
    Vec2 m_max;
};

// The same with a depth
class Box {
public:
    Box() : m_min(Vec3()), m_max(Vec3()) {}

    const Vec3& GetMin() const { return m_min; }
    const Vec3& GetMax() const { return m_max; }

    void Add(const Box& x)
    {
        SetMin(x.m_min);
        SetMax(x.m_max);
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
