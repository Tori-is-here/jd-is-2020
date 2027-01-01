#include "Frise.h"

namespace engine {

f32 Frise::GetShortLength(const FriseConfig* config) const
{
    return config->m_unk130 * (m_builder->m_unk1C.m_y * m_builder->m_unk8);
}

f32 Frise::GetShortBendLength(const FriseConfig* config) const
{
    return config->m_unk134 * (m_builder->m_unk1C.m_y * m_builder->m_unk8);
}

void Frise::MakeEdges(FriseEdges& edges)
{
    u32 count = m_points.GetSize();
    if (count < 2)
        return;
    edges.Reserve(count);
    FriseEdge edge;
    {
        const PointList::Point& point = m_points.GetPoints()[0];
        edge.m_position = point.m_position;
        edge.m_flags = point.m_type;
        edge.m_scale = edge.m_pointScale = point.m_scale;
        edge.m_unk84_0 = point.m_unk18;
        edge.m_startSize = edge.m_scale * m_builder->m_unk1C.m_x;
        edge.m_point = 0;
    }
    for (u32 i = 1; i < count; ++i)
    {
        const PointList::Point& point = m_points.GetPoints()[i];
        if (SetEdgeVector(edge, point.m_position - edge.m_position))
        {
            f32 scale = point.m_scale;
            edge.m_endSize = m_builder->m_unk1C.m_x * scale;
            edges.push_back(edge);
            edge.m_position = point.m_position;
            edge.m_flags = point.m_type;
            edge.m_scale = edge.m_pointScale = point.m_scale;
            edge.m_startSize = edge.m_scale * m_builder->m_unk1C.m_x;
            edge.m_unk84_0 = point.m_unk18;
            edge.m_point = i;
        }
    }
    if (!edges.size())
    {
        u32 last = count - 1;
        const PointList::Point& point = m_points.GetPoints()[last];
        edge.m_position = point.m_position;
        edge.m_scale = edge.m_pointScale = point.m_scale;
        edge.m_startSize = edge.m_endSize = edge.m_scale * m_builder->m_unk1C.m_x;
        edge.m_point = last;
        edge.m_position.m_x -= 0.01f;
        SetEdgeVector(edge, Vec2(0.02f, 0.0f));
        edges.push_back(edge);
    }
    m_builder->m_edgeCount = edges.size();
    m_builder->m_unk4 = m_builder->m_edgeCount * 3;
}

void Frise::RemoveEdge(FriseEdges& edges, u32 index, u32 previous, u32 before) const
{
    FriseEdge& edge = edges[index];
    FriseEdge& last = edges[previous];
    edge.m_isUsed = 0;
    last.m_isCut = 0;
    last.m_scale = last.m_pointScale;
    last.m_endSize = edge.m_endSize;
    last.m_from = 0.0f;
    last.m_to = 1.0f;
    if (before != previous)
    {
        FriseEdge& first = edges[before];
        if (first.m_isCut)
        {
            first.m_isCut = 0;
            last.m_position = AddEach(first.m_position, first.m_vector);
        }
    }
    SetEdgeVector(last, AddEach(edge.m_position, edge.m_vector) - last.m_position);
}

void Frise::SetEdgeStart(FriseEdge& edge, const Vec2& position) const
{
    edge.m_position = position;
    SetEdgeVector(edge, AddEach(edge.m_position, edge.m_vector) - position);
}

bbool Frise::SetEdgeVector(FriseEdge& edge, const Vec2& vector) const
{
    edge.m_vector = vector;
    edge.m_direction = vector;
    edge.m_direction.Normalize();
    edge.m_normal = GetNormal(edge.m_direction);
    return edge.m_direction != Vec2::c_zero;
}

void Frise::FinishEdges(const FriseConfig* config, FriseEdges& edges)
{
    u32 used = 0;
    for (u32 i = 0, to = 0; i < m_builder->m_edgeCount; ++to, ++i)
    {
        for (; i < m_builder->m_edgeCount; ++i)
        {
            FriseEdge& edge = edges[i];
            if (edge.m_isUsed)
            {
                const Vec2 high = edge.m_endHigh - edge.m_startHigh;
                bbool isMoved = to != i;
                const Vec2 low = edge.m_endLow - edge.m_startLow;
                edge.m_endLow = AddEach(edge.m_startLow, low * edge.m_to);
                edge.m_endHigh = AddEach(edge.m_startHigh, edge.m_to * high);
                edge.m_startLow = AddPairs(edge.m_startLow, low * edge.m_from);
                edge.m_startHigh = AddEach(edge.m_startHigh, edge.m_from * high);
                if (i != to)
                    edges[to] = edges[i];
                ++used;
                break;
            }
        }
    }
    m_builder->m_edgeCount = used;
    if (!m_points.IsLoop() ? 0 : HasOneEdge())
        MakeRing(edges);
    else
        ConnectEdges(config, edges);
}

void Frise::SetCorners(FriseConfig* config, FriseEdge& edge) const
{
    const Vec2 start = edge.m_normal * edge.m_startSize;
    Vec2 end = edge.m_normal * edge.m_endSize;
    Vec2 endPosition = edge.m_position + edge.m_vector;
    edge.m_startLow = SubtractEach(edge.m_position, start * config->m_origin);
    edge.m_startHigh = AddEach(edge.m_startLow, start);
    edge.m_endLow = SubtractEach(endPosition, end * config->m_origin);
    edge.m_endHigh = edge.m_endLow + end;
}

inline bbool IsBehind(const FriseEdge& edge, const Vec2& a, const Vec2& b)
{
    if (Dot(edge.m_vector, SubtractPairs(a, edge.m_position)) < -0.00001f || Dot(edge.m_vector, SubtractEach(b, edge.m_position)) < -0.00001f)
        return 1;
    return 0;
}

inline bbool Frise::FindLowCorner(FriseEdge& edge, const FriseEdge& previous) const
{
    Vec2 end = AddPairs(edge.m_position, edge.m_bend);
    Vec2 a, b;
    IntersectLines(edge.m_position, end, previous.m_startLow, previous.m_endLow, a);
    IntersectLines(edge.m_position, end, edge.m_startLow, edge.m_endLow, b);
    if (edge.m_angle > 0.0f && IsBehind(edge, a, b))
        return 0;
    edge.m_low = AddEach(a, b) * 0.5f;
    return 1;
}

inline bbool Frise::FindHighCorner(FriseEdge& edge, const FriseEdge& previous) const
{
    Vec2 end = AddPairs(edge.m_position, edge.m_bend);
    Vec2 a, b;
    IntersectLines(edge.m_position, end, previous.m_startHigh, previous.m_endHigh, a);
    IntersectLines(edge.m_position, end, edge.m_startHigh, edge.m_endHigh, b);
    if (edge.m_angle < 0.0f && IsBehind(edge, a, b))
        return 0;
    edge.m_high = AddPairs(a, b) * 0.5f;
    return 1;
}

inline bbool IsNear(f32 a, f32 b, f32 tolerance)
{
    f32 difference = a - b;
    return AbsSingle(difference) <= tolerance;
}

inline bbool IsUnit(const Vec2& x) { return IsNear(GetSquaredLength(x), 1.0f, 0.00001f); }

inline f64 ArcCos(f32 x)
{
    f32 result;
    if (x > 1.0f)
        result = 0.0f;
    else if (x < -1.0f)
        result = 3.1415927f;
    else
        result = acos(x);
    return result;
}

bbool Frise::BendEdge(FriseConfig* config, FriseEdge& edge, FriseEdge& previous, f32 length, f32& cos) const
{
    if (!IsUnit(edge.m_direction) || !IsUnit(previous.m_direction))
        return 0;
    length *= edge.m_scale;
    edge.m_startSize = edge.m_scale * m_builder->m_unk1C.m_x;
    previous.m_endSize = edge.m_startSize;
    SetCorners(config, edge);
    SetCorners(config, previous);
    cos = Dot(previous.m_direction, edge.m_direction);
    if (cos + 0.00001f >= 1.0f)
    {
        cos = 1.0f;
        edge.m_low = edge.m_startLow;
        edge.m_high = edge.m_startHigh;
        edge.m_bend = edge.m_normal;
        edge.m_angle = 0.0f;
        return 1;
    }
    if (cos - 0.00001f <= -1.0f)
    {
        cos = -1.0f;
        if (1.0f == config->m_origin)
        {
            edge.m_high = edge.m_position;
            edge.m_low = AddEach(edge.m_position, previous.m_direction * length);
            edge.m_bend = -previous.m_direction;
            edge.m_angle = -3.1415927f;
            return 1;
        }
        if (0.0f == config->m_origin)
        {
            edge.m_low = edge.m_position;
            edge.m_high = edge.m_position + previous.m_direction * length;
            edge.m_bend = previous.m_direction;
            edge.m_angle = 3.1415927f;
            return 1;
        }
        return 0;
    }
    edge.m_bend = (edge.m_normal + previous.m_normal) * 0.5f;
    edge.m_bend.Normalize();
    const f32 angle = ArcCos(Dot(edge.m_normal, previous.m_normal));
    edge.m_angle = angle * -Select(Dot(edge.m_vector, edge.m_bend), 1.0f, -1.0f);
    if (1.0f == config->m_origin && edge.m_angle < 0.0f)
    {
        if (!FindLowCorner(edge, previous))
            return 0;
        edge.m_high = edge.m_position;
    }
    else if (0.0f == config->m_origin && edge.m_angle > 0.0f)
    {
        edge.m_low = edge.m_position;
        if (!FindHighCorner(edge, previous))
            return 0;
    }
    else
    {
        if (!FindLowCorner(edge, previous))
            return 0;
        if (!FindHighCorner(edge, previous))
            return 0;
    }
    if (GetSquaredLength(SubtractPairs(edge.m_high, edge.m_low)) > length * length)
    {
        if (edge.m_angle >= 0.0f)
            edge.m_high = edge.m_low + edge.m_bend * length;
        else
            edge.m_low = SubtractEach(edge.m_high, edge.m_bend * length);
    }
    return 1;
}

bbool Frise::CutEdges(FriseEdge& edge, FriseEdge& previous, const f32& cos) const
{
    if (1.0f == cos || -1.0f == cos)
    {
        previous.m_to = 1.0f;
        edge.m_from = 0.0f;
        return 0;
    }
    Vec2 corner = edge.m_low;
    if (edge.m_angle < 0.0f)
        corner = edge.m_high;
    Vec2 side = SubtractPairs(corner, previous.m_normal);
    if (!IntersectLines(previous.m_position, edge.m_position, corner, side, previous.m_to)
        || 0.001f + previous.m_to < 0.0f || previous.m_to + m_builder->m_unk2C < previous.m_from || previous.m_to - 0.001f > 1.0f)
        return 1;
    Vec2 end = AddEach(edge.m_position, edge.m_vector);
    side = SubtractEach(corner, edge.m_normal);
    if (!IntersectLines(edge.m_position, end, corner, side, edge.m_from) || edge.m_from - 0.001f > 1.0f || 0.001f + edge.m_from < 0.0f)
        return 1;
    previous.m_to = Max(previous.m_to, previous.m_from);
    return 0;
}

void Frise::GoBack(u32& index, u32& previous, const u32* list) const
{
    if (!previous)
        index = 1;
    else
        index = previous;
    previous = list[index];
}

bbool Frise::SplitEdge(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous)
{
    if (0.0f == edges[index].m_angle || Unk27BF78(edges[index]) || Unk27BF78(edges[previous]))
        return 0;
    if (m_builder->m_edgeCount >= m_builder->m_unk4)
        return 0;
    switch (config->m_kind)
    {
    case 3:
    case 11:
        return Unk27E7E0(edges, config, index, previous);
    case 5:
        return Unk2888D0(edges, config, index, previous);
    default:
        return 0;
    }
}

inline bbool Frise::FindEdgeBefore(const FriseEdges& edges, u32 index, u32& before) const
{
    if (m_points.IsLoop())
    {
        before = FindPreviousInLoop(edges, index);
        return index != before;
    }
    s32 i = index - 1;
    if (FindPrevious(edges, i))
    {
        before = i;
        return index != before;
    }
    return 0;
}

bbool Frise::IsBend(const FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous) const
{
    switch (config->m_kind)
    {
    case 0: {
        u32 before = 0;
        return FindEdgeBefore(edges, previous, before) && Unk28F4D8(edges, config, index, previous, before);
    }
    case 3:
    case 11: {
        u32 before = 0;
        return FindEdgeBefore(edges, previous, before) && Unk280670(edges, index, previous, before);
    }
    case 5: {
        u32 before = 0;
        return FindEdgeBefore(edges, previous, before) && Unk28A96C(edges, index, previous, before);
    }
    case 2:
    case 6:
    case 13:
        return CountEdges(edges) == 1;
    default:
        return 0;
    }
}

bbool Frise::AverageScale(FriseEdge& edge, FriseEdge& previous) const
{
    if (HasSameScale(edge, previous))
        return 0;
    f32 scale = 0.5f * (edge.m_scale + previous.m_scale);
    edge.m_scale = scale;
    previous.m_scale = scale;
    return 1;
}

void Frise::ConnectEdges(const FriseConfig* config, FriseEdges& edges)
{
    u32 count = m_builder->m_edgeCount;
    if (count <= 1)
        return;
    FriseEdge* before = NULL;
    bbool isClosed = 0;
    u32 i = 1;
    if (m_points.IsLoop())
    {
        i = 0;
        isClosed = CountCutEdges(edges) == count;
        if (count > 2)
        {
            u32 last = (m_builder->m_edgeCount - 2) % m_builder->m_edgeCount;
            before = &edges[last];
        }
    }
    for (; i < m_builder->m_edgeCount; ++i)
    {
        FriseEdge& previous = edges[(i + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
        ConnectEdge(edges[i], previous, before, isClosed);
        before = &previous;
    }
    if (isClosed)
    {
        // All of them meet at the same corner
        const FriseEdge& last = edges[m_builder->m_edgeCount - 1];
        if (last.m_angle > 0.0f)
        {
            Vec2 corner = last.m_low;
            for (u32 j = 0; j < m_builder->m_edgeCount; ++j)
            {
                edges[j].m_startLow = edges[j].m_endLow = edges[j].m_low = corner;
            }
        }
        else
        {
            Vec2 corner = last.m_high;
            for (u32 j = 0; j < m_builder->m_edgeCount; ++j)
            {
                Vec2& high = edges[j].m_high;
                high = corner;
                edges[j].m_startHigh = edges[j].m_endHigh = high;
            }
        }
    }
    else if (m_points.IsLoop())
    {
        if (m_builder->m_edgeCount > 3)
        {
            FriseEdge& last = edges[m_builder->m_edgeCount - 1];
            if (last.m_isCut)
            {
                last.m_endLow = last.m_startLow;
                last.m_endHigh = last.m_startHigh;
                FriseEdge& first = edges[0];
                if (first.m_angle > 0.0f)
                {
                    if (!first.m_isCut)
                    {
                        first.m_low = last.m_endLow;
                        first.m_startLow = first.m_low;
                    }
                    if (first.m_isCut)
                        first.m_endLow = first.m_startLow;
                }
                else
                {
                    first.m_high = last.m_endHigh;
                    first.m_startHigh = first.m_high;
                    if (first.m_isCut)
                        first.m_endHigh = first.m_startHigh;
                }
            }
        }
    }
    else
    {
        FriseEdge& last = edges[m_builder->m_edgeCount - 1];
        if (last.m_isCut)
        {
            last.m_endLow = last.m_startLow;
            last.m_endHigh = last.m_startHigh;
        }
    }
}

inline f32 GetSign(f32 x) { return Select(x, 1.0f, -1.0f); }
inline bbool HasSameSign(const f32& a, const f32& b) { return Select(a, 1.0f, -1.0f) == Select(b, 1.0f, -1.0f); }

inline f32 GetSide(const FriseEdge& edge) { return Select(edge.m_angle, 1.0f, -1.0f); }
inline f32 GetSide2(FriseEdge& edge) { return Select(edge.m_angle, 1.0f, -1.0f); }
inline f32 GetSign3(f32* x) { return Select(*x, 1.0f, -1.0f); }
inline f32 GetSign4(f32& x) { return Select(x, 1.0f, -1.0f); }
inline f32 GetSign5(const f32& from)
{
    register const f32* p = &from;
    register f32 x, a = 1.0f, b = -1.0f;
    asm
    {
        lfs x, 0(p)
        fsel x, x, a, b
    }
    return x;
}

void Frise::ConnectEdge(FriseEdge& edge, FriseEdge& previous, FriseEdge* before, bbool isClosed) const
{
    if (previous.m_isCut)
    {
        previous.m_endLow = previous.m_startLow;
        previous.m_endHigh = previous.m_startHigh;
    }
    if (3.1415927f == edge.m_angle || -3.1415927f == edge.m_angle)
        return;
    if (previous.m_isCut && GetSign(previous.m_angle) == GetSign(edge.m_angle))
    {
        if (edge.m_angle > 0.0f)
        {
            if (before && (!before->m_isCut || before->m_angle < 0.0f || isClosed))
            {
                Vec2 corner = AddPairs(edge.m_low, previous.m_low) * 0.5f;
                Vec2 offset = (corner - previous.m_low);
                previous.m_low = corner;
                edge.m_low = corner;
                edge.m_startLow = corner;
                previous.m_endLow = corner;
                previous.m_endHigh = previous.m_endHigh + offset;
                before->m_endLow = corner;
                if (before->m_isCut)
                    before->m_startLow = corner;
            }
            else
            {
                Vec2 corner = previous.m_low;
                edge.m_low = corner;
                edge.m_startLow = corner;
                previous.m_endLow = corner;
            }
        }
        else
        {
            if (before && (!before->m_isCut || before->m_angle > 0.0f || isClosed))
            {
                Vec2 corner = AddPairs(edge.m_high, previous.m_high) * 0.5f;
                const Vec2 offset = SubtractEach(corner, previous.m_high);
                previous.m_high = corner;
                edge.m_high = corner;
                edge.m_startHigh = corner;
                previous.m_endHigh = corner;
                previous.m_endLow += offset;
                before->m_endHigh = corner;
                if (before->m_isCut)
                    before->m_startHigh = corner;
            }
            else
            {
                Vec2 corner = previous.m_high;
                edge.m_high = corner;
                edge.m_startHigh = corner;
                previous.m_endHigh = corner;
            }
        }
    }
    else
    {
        if (edge.m_angle > 0.0f)
        {
            edge.m_startLow = edge.m_low;
            previous.m_endLow = edge.m_low;
        }
        else
        {
            edge.m_startHigh = edge.m_high;
            previous.m_endHigh = edge.m_high;
        }
    }
    if (previous.m_isCut)
    {
        previous.m_startLow = previous.m_endLow;
        previous.m_startHigh = previous.m_endHigh;
    }
    f32 tolerance = 0.01f;
    Vec2 start = GetStartSide(edge);
    f32 endSize = GetSquaredLength(GetEndSide(previous));
    f32 startSize = GetSquaredLength(start);
    if (startSize < endSize - tolerance || startSize > endSize + tolerance || edge.m_isCut)
    {
        previous.m_endSize = sqrt(endSize);
        edge.m_startSize = sqrt(startSize);
        if (edge.m_startSize == previous.m_endSize)
            edge.m_startSize -= 0.00001f;
    }
}

f32 Frise::GetMinimum(const FriseEdges& edges, const FriseConfig* config, u32 index, u32 previous, f32 length, f32 bendLength) const
{
    f32 result = length;
    if (IsBend(edges, config, index, previous))
        result = bendLength;
    result *= 0.5f * (edges[index].m_scale + edges[previous].m_scale);
    return result;
}

inline f32 AtLeast(const f32& low, f32 x) { return Max(low, x); }

void Frise::UpdateLength(FriseEdge& edge) const
{
    f32 length = SquareRoot(GetSquaredLength(edge.m_vector));
    edge.m_length = AtLeast(0.0f, (edge.m_to - edge.m_from) * length);
}

bbool Frise::IsTooShort(const FriseEdges& edges, const FriseEdge& edge, const FriseEdge& next, s32 previous, f32 length) const
{
    if (Unk27BF78(edge) || Unk27BF78(next))
        return 0;
    if (previous > -1 && previous < s32(m_builder->m_edgeCount) && Unk27BF78(edges[previous]))
        return 0;
    return edge.m_length <= length;
}

inline void MoveEdge(FriseEdge& edge, const Vec2& offset)
{
    edge.m_position -= offset;
    edge.m_high -= offset;
    edge.m_low -= offset;
    edge.m_startLow -= offset;
    edge.m_startHigh -= offset;
    edge.m_endLow -= offset;
    edge.m_endHigh -= offset;
}
inline void MoveEdge2(FriseEdge& edge, Vec2 offset)
{
    edge.m_position -= offset;
    edge.m_high -= offset;
    edge.m_low -= offset;
    edge.m_startLow -= offset;
    edge.m_startHigh -= offset;
    edge.m_endLow -= offset;
    edge.m_endHigh -= offset;
}

void Frise::JoinEdge(FriseEdges& edges, u32 index, u32 next) const
{
    FriseEdge& edge = edges[index];
    FriseEdge& other = edges[next];
    f32 length = edge.m_length;
    edge.m_isCut = 1;
    edge.m_length = 0.0f;
    edge.m_to = edge.m_from;
    if (length < 0.01f)
        return;
    u32 i = next + 1;
    bbool hasNext = FindNext(edges, i);
    if (!hasNext && m_points.IsLoop())
        return;
    bbool isConnected = hasNext != 0;
    const Vec2 offset = edge.m_direction * length;
    MoveEdge2(other, offset);
    if (hasNext)
    {
        FriseEdge& after = edges[i];
        Vec2 end = AddEach(after.m_position, after.m_vector);
        after.m_position = AddPairs(other.m_position, other.m_vector);
        after.m_vector = SubtractPairs(end, after.m_position);
        after.m_direction = after.m_vector;
        after.m_direction.Normalize();
        after.m_normal = GetNormal(after.m_direction);
    }
}

bbool Frise::FindNext(const FriseEdges& edges, u32& index) const
{
    for (; index < m_builder->m_edgeCount; ++index)
    {
        if (edges[index].m_isUsed)
            return 1;
    }
    return 0;
}

bbool Frise::FindPrevious(const FriseEdges& edges, s32& index) const
{
    for (; index >= 0; --index)
    {
        if (edges[index].m_isUsed)
            return 1;
    }
    return 0;
}

void Frise::MakeRing(FriseEdges& edges)
{
    const FriseConfig* config = GetConfig();
    if (!config)
        return;
    m_builder->m_edgeCount = 4;
    edges.clear();
    Vec2 center = Vec2::c_zero;
    u32 count = m_points.GetSize() - 1;
    for (u32 i = 0; i < count; ++i)
        center += m_points.GetPosition(i);
    f32 inverse = 1.0f / f32(count);
    center = center * Vec2(Repeat(inverse));
    Vec2 direction = SubtractPairs(m_points.GetPosition(1), m_points.GetPosition(0));
    direction.Normalize();
    Vec2 normal;
    if (IsNearlyEqual(direction, Vec2::c_zero, 0.0f))
        normal = Vec2::c_up;
    else
        normal = GetNormal(direction);
    Vec2 top = AddPairs(center, normal);
    bbool isInside = Dot(normal, (m_points.GetPosition(0) - center)) < -0.001f;
    f32 step = 6.2831855f * (1.0f / f32(m_builder->m_edgeCount));
    f32 height = m_builder->m_unk1C.m_x * config->m_unk120;
    f32 bendAngle = 0.5f * step;
    f32 angle = 0.0f;
    if (isInside)
    {
        step = -step;
        bendAngle = -bendAngle;
    }
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        FriseEdge edge;
        edge.m_position = center;
        edge.m_isCut = 1;
        edge.m_length = 0.0f;
        edge.m_from = 0.0f;
        edge.m_to = 0.0f;
        edge.m_normal = RotateAround(top, center, GetDirection(angle)) - center;
        edge.m_angle = step;
        edge.m_bend = SubtractPairs(RotateAround(top, center, GetDirection(bendAngle)), center);
        f32 size = m_builder->m_unk1C.m_x;
        edge.m_startSize = size;
        edge.m_endSize = size;
        if (!isInside)
        {
            edge.m_vector = -GetNormal(edge.m_normal);
            edge.m_high = center + edge.m_bend * height;
            edge.m_low = center;
            edge.m_startLow = center;
            edge.m_startHigh = center + edge.m_normal * size;
        }
        else
        {
            edge.m_vector = GetNormal(edge.m_normal);
            edge.m_high = center;
            edge.m_low = center + edge.m_bend * height;
            edge.m_startLow = center + edge.m_normal * size;
            edge.m_startHigh = center;
        }
        edge.m_direction = edge.m_vector;
        edge.m_direction.Normalize();
        angle -= step;
        bendAngle -= step;
        edge.m_endLow = edge.m_startLow;
        edge.m_endHigh = edge.m_startHigh;
        edges.push_back(edge);
    }
}

bbool Frise::IsHole(const FriseEdge& edge) const { return edge.m_flags & FriseEdge::Flag_Hole; }

bbool Frise::Unk27BF78(const FriseEdge& edge) const
{
    return m_builder->m_unk34_2 && (edge.m_flags & FriseEdge::Flag_Unk2);
}

bbool Frise::Unk27BFA8(const FriseEdgeRun& run, const FriseEdges& edges) const
{
    for (u32 i = 0; i < run.m_count; ++i)
    {
        if (edges[(run.m_first + i) % m_builder->m_edgeCount].m_unk84_0)
            return 1;
    }
    return 0;
}

void Frise::CopySizes(FriseEdge& edge, FriseEdge& first, FriseEdge& last) const
{
    edge.m_scale = last.m_scale;
    edge.m_startSize = first.m_endSize;
    edge.m_endSize = last.m_startSize;
}

Vec2 Frise::GetStart(const FriseEdge& edge, f32 height) const { return edge.m_startLow + GetStartSide(edge) * height; }

Vec2 Frise::GetEnd(const FriseEdge& edge, f32 height) const { return edge.m_endLow + GetEndSide(edge) * height; }

Vec2 Frise::GetCorner(const FriseEdge& edge, f32 height) const { return AddEach(edge.m_low, SubtractPairs(edge.m_high, edge.m_low) * height); }

Vec2 Frise::GetStartSide(const FriseEdge& edge) const { return SubtractEach(edge.m_startHigh, edge.m_startLow); }

Vec2 Frise::GetEndSide(const FriseEdge& edge) const { return SubtractEach(edge.m_endHigh, edge.m_endLow); }

bbool Frise::HasSameSize(const FriseEdge& edge, const FriseEdge& next) const { return edge.m_endSize == next.m_startSize; }

u32 Frise::CountEdges(const FriseEdges& edges) const
{
    u32 count = 0;
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        if (edges[i].m_isUsed)
            ++count;
    }
    return count;
}

u32 Frise::CountCutEdges(const FriseEdges& edges) const
{
    u32 count = 0;
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        if (edges[i].m_isUsed && edges[i].m_isCut)
            ++count;
    }
    return count;
}

// The game compares the scale with itself
bbool Frise::HasSameScale(const FriseEdge& edge, const FriseEdge& previous) const
{
    return IsNear(edge.m_scale, edge.m_scale, 0.00001f);
}

void Frise::GetStartCorners(const FriseConfig* config, const FriseEdge& edge, Vec2& low, Vec2& high) const
{
    const PointList::Point& point = m_points.GetPoints()[edge.m_point];
    const Vec2& normal = GetNormal(point.m_direction);
    const f32 size = point.m_scale * m_builder->m_unk1C.m_x;
    Vec2 height = normal * size;
    low = SubtractEach(SubtractPairs(point.m_position, normal * size * config->m_origin), point.m_direction * 0.001f);
    high = low + height;
}

void Frise::GetEndCorners(const FriseConfig* config, const FriseEdge& edge, Vec2& low, Vec2& high, u32 point) const
{
    const PointList::Point& start = m_points.GetPoints()[edge.m_point];
    const PointList::Point& end = m_points.GetPoints()[point];
    Vec2 normal = GetNormal(start.m_direction);
    f32 size = m_builder->m_unk1C.m_x * end.m_scale;
    Vec2 origin = size * normal * config->m_origin;
    Vec2 height = normal * size;
    low = SubtractPairs(end.m_position, origin) + 0.001f * start.m_direction;
    high = low + height;
}

u32 Frise::GetNext(u32 index) const { return (index + 1) % m_builder->m_edgeCount; }

u32 Frise::GetPrevious(u32 index) const { return (index + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount; }

void Frise::InsertEdge(FriseEdges& edges, const FriseEdge& edge, u32 index)
{
    if (!index)
        edges.push_back(edge);
    else
        edges.insert(edges.begin() + index, edge);
    ++m_builder->m_edgeCount;
}

}  // namespace engine