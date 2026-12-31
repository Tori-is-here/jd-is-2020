#include "PhysShape.h"

namespace engine {

void PhysCollider::UpdateBounds()
{
    if (m_changed)
    {
        m_shape->GetBounds(m_position, m_previousPosition, m_angle, m_bounds);
        m_changed = 0;
    }
}

void PhysShapeCircle::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    serializer.Unk10(NULL);
    serializer.SerializeF32(NULL, m_radius);
}

void PhysShapeCircle::GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const
{
    Vec2 low(position.m_x - m_radius, position.m_y - m_radius);
    Vec2 high(position.m_x + m_radius, position.m_y + m_radius);
    Vec2 previousLow(previous.m_x - m_radius, previous.m_y - m_radius);
    Vec2 previousHigh(previous.m_x + m_radius, previous.m_y + m_radius);
    bounds.SetPoints(low, high, previousLow, previousHigh);
}

void PhysShapePolyline::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    serializer.Unk10(NULL);
}

void PhysShapePolyline::GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const
{
    bounds = m_line->GetBounds();
}

void PhysShapeMovingPolyline::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PhysShapeMovingPolyline::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.Unk0C(NULL);
    PhysShapePolyline::SerializeMembers(serializer, flags);
    serializer.Unk10(NULL);
}

PhysShapeMovingPolyline::PhysShapeMovingPolyline(PolyLine* line) { SetLine(line); }

void PhysShapeMovingPolyline::SetLine(PolyLine* line)
{
    m_line = line;
    m_previous.CopyPoints(*line);
    m_moved = 0;
}

void PhysShapeMovingPolyline::Update()
{
    if (m_moved)
    {
        m_previous.CopyPoints(*m_line);
        m_moved = 0;
    }
}

void PhysShapeMovingPolyline::GetBounds(const Vec2& position, const Vec2& previous, f32 angle, Aabb& bounds) const
{
    bounds = m_line->GetBounds();
    bounds.Extend(m_previous.GetBounds());
}

}  // namespace engine
