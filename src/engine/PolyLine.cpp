#include "PolyLine.h"

#include "Engine.h"
#include "PhysShape.h"
#include "Pickable.h"
#include "Serializer.h"

#include <stdio.h>

namespace engine {

inline void PointList::UpdateEdge(u32 i)
{
    Point& point = m_points[i];
    FloatPair to = m_points[i + 1].m_position.Load();
    FloatPair from = point.m_position.Load();
    FloatPair edge = Subtract(to, from);
    point.m_edge.Store(edge);
    point.m_length = SquareRoot(GetSum(Multiply2(edge, edge)));
    if (point.m_length > 0.0f)
        point.m_direction.Store(Multiply2(edge, Repeat(1.0f / point.m_length)));
    else
        point.m_direction = Vec2(0.0f, 0.0f);
}

const char* PointList::Point::GetTypeName() { return NULL; }

void PointList::Point::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PointList::Point::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeVec2(NULL, m_position);
    serializer.SerializeF32(NULL, m_scale);
    serializer.SerializeS32(NULL, m_unk18);
    serializer.BeginEnum(NULL, m_type);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Unk0, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Unk1, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Unk2, NULL);
    if (serializer.m_flags & Serializer::Flag_Unk2)
        serializer.DescribeEnumValue(Type_Unk3, NULL);
    serializer.EndEnum();
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
    {
        serializer.SerializeVec2(NULL, m_edge);
        serializer.SerializeVec2(NULL, m_direction);
        serializer.SerializeF32(NULL, m_length);
        serializer.SerializeId(NULL, m_material);
    }
    serializer.EndCondition();
}

void PointList::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PointList::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeVector(serializer, m_points, flags);
    serializer.SerializeS32(NULL, m_isLoop);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
        serializer.SerializeF32(NULL, m_length);
    serializer.EndCondition();
}

const char* PolyLineConnection::GetTypeName()
{
    static char s_name[0x100];
    snprintf(s_name, sizeof(s_name), "%s.%s", NULL, NULL);
    return s_name;
}

void PolyLine::Serialize(Serializer& serializer, u32 flags)
{
    serializer.BeginClass(sizeof(*this), 4);
    if (serializer.BeginItem(NULL, 0))
    {
        SerializeMembers(serializer, flags);
        serializer.EndObject();
    }
}

void PolyLine::SerializeMembers(Serializer& serializer, u32 flags)
{
    SerializeMember(serializer, m_points, flags);
    SerializeMember(serializer, m_bounds, flags);
    if (serializer.BeginCondition(flags, Serializer::Condition_Unk400))
        SerializeMember(serializer, m_connection, flags);
    serializer.EndCondition();
}

PolyLine::PolyLine() : m_owner(NULL), m_collider(NULL), m_shape(NULL), m_unk14(0.0f), m_object(NULL), m_depth(0.0f), m_changed(1), m_isHandleRemoved(0)
{
    m_connection.m_owner = this;
}

PolyLine::~PolyLine()
{
    Clear();
    if (m_isHandleRemoved)
        m_handle = Handle();
}

void PolyLine::RemoveHandle()
{
    if (!m_isHandleRemoved)
    {
        if (m_handle.IsValid())
            GetHandles()->Remove(Handle(m_handle));
        m_isHandleRemoved = 1;
    }
}

PointList::~PointList() { m_points.clear(); }

void PointList::Add(const Vec2& position, s32 index)
{
    Point point(position);
    if (index < 0 || index >= s32(m_points.size()))
        m_points.push_back(point);
    else
    {
        Vector<Point>::Iterator at = m_points.begin();
        for (s32 i = 0; i < index; ++i)
            ++at;
        m_points.insert(at, u32(1), point);
    }
}

void PointList::SetPosition(const Vec2& position, u32 index) { m_points[index].m_position = position; }

void PointList::UpdateEdges()
{
    if (!m_points.size())
        return;
    if (m_isLoop && m_points.size() > 2)
        m_points[m_points.size() - 1].m_position = m_points[0].m_position;
    m_length = 0.0f;
    for (u32 i = 0; i < m_points.size() - 1; ++i)
    {
        UpdateEdge(i);
        m_length += m_points[i].m_length;
    }
}

void PolyLine::Update()
{
    u32 count = m_points.GetSize();
    if (count)
    {
        m_changed = 0;
        m_points.UpdateLoop();
        m_points.UpdateEdges();
        if (m_object)
            m_depth = m_object->GetDepth();
        if (m_collider)
            m_collider->SetChanged();
        m_bounds.SetMin(m_points.GetPosition(0));
        m_bounds.SetMax(m_points.GetPosition(0));
        for (u32 i = 1; i < count; ++i)
            m_bounds.AddPoint(m_points.GetPosition(i));
    }
}

void PointList::SetMaterial(const StringId& material)
{
    for (u32 i = 0; i < m_points.size(); ++i)
        SetMaterial(material, i);
}

void PointList::SetMaterial(const StringId& material, u32 index) { m_points[index].m_material = material; }

void PolyLine::Clear()
{
    m_points.Clear();
    m_connection.Clear();
}

void PointList::ChangeLoop(bbool isLoop)
{
    if (isLoop != m_isLoop)
        m_loopChanged = 1;
}

void PointList::SetLoop(bbool isLoop)
{
    m_isLoop = isLoop;
    m_loopChanged = 0;
}

void PointList::UpdateLoop()
{
    if (m_loopChanged)
    {
        if (m_points.size() < 2)
            return;
        m_loopChanged = 0;
        m_isLoop = !m_isLoop;
        if (m_isLoop)
        {
            Vec2 first = m_points[0].m_position;
            if (!IsNearlyEqual(m_points[m_points.size() - 1].m_position, first, 0.00001f))
                m_points.push_back(Point(first));
        }
        else if (m_points.size() >= 3)
        {
            u32 last = m_points.size() - 1;
            if (last < m_points.size())
                m_points.RemoveAt(last);
        }
    }
}

void PolyLineConnection::Clear()
{
    if (m_previous)
    {
        m_previous->m_connection.m_next = NULL;
        m_previous = NULL;
        m_index = -1;
    }
    if (m_next)
    {
        Disconnect(m_next);
        m_next->m_connection.m_previous = NULL;
        m_next = NULL;
    }
}

void PolyLineConnection::Disconnect(PolyLine* line)
{
    if (line->m_points.GetSize())
    {
        line->m_points.SetPosition(line->m_connection.m_position, 0);
        line->m_points.UpdateEdge(0);
    }
}

void PolyLineConnection::Connect(PolyLine* previous)
{
    m_previous = previous;
    previous->m_connection.m_next = m_owner;
}

void PolyLineConnection::Connect(PolyLine* previous, const Vec2& position)
{
    m_previous = previous;
    previous->m_connection.m_next = m_owner;
    m_position = m_owner->m_points.GetPosition(0);
    m_owner->m_points.SetPosition(position, 0);
    m_owner->m_points.UpdateEdge(0);
}

void PointList::ResetScale()
{
    u32 count = m_points.size();
    for (u32 i = 0; i < count; ++i)
        m_points[i].SetScale(1.0f);
}

void PolyLine::CopyPoints(const PolyLine& x)
{
    m_depth = x.m_depth;
    m_points = x.m_points;
    m_bounds = x.m_bounds;
    m_changed = x.m_changed;
    if (m_collider)
        m_collider->SetChanged();
}

const char* PointList::GetTypeName() { return NULL; }

}  // namespace engine
