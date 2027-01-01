#include "Frise.h"

namespace engine {

// The points of lines along a frieze. They are for its collision, and for the
// area that is filled

// How far apart two points of a circle are
f32 Frise::GetChord(f32 angle, f32 radius) const
{
    return 2.0f * radius * Sin(0.5f * angle);
}

// With round corners
void Frise::Unk297A64(FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, u32 offset, u32 rest, bbool isCollision, f32 height, f32 smoothness) const
{
    const FriseEdge* previous = &edges[(run.m_first + offset) % m_builder->m_edgeCount];
    for (u32 i = offset + 1; i < run.m_count - rest; ++i)
    {
        const FriseEdge* edge = &edges[(run.m_first + i) % m_builder->m_edgeCount];
        if (!AddHolePoints(config, points, *edge, *previous, isCollision, height, height))
        {
            if (0.0f == edge->m_angle)
                points.Add(GetStart(*edge, height));
            else
                AddRoundCorner(points, *edge, *previous, height, smoothness);
        }
        previous = edge;
    }
}

// With sharp corners
void Frise::Unk297C28(FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, u32 offset, u32 rest, bbool isCollision, f32 height) const
{
    const FriseEdge* previous = &edges[(run.m_first + offset) % m_builder->m_edgeCount];
    for (u32 i = offset + 1; i < run.m_count - rest; ++i)
    {
        const FriseEdge* edge = &edges[(run.m_first + i) % m_builder->m_edgeCount];
        if (!AddHolePoints(config, points, *edge, *previous, isCollision, height, height))
        {
            if (0.0f == edge->m_angle)
                points.Add(GetStart(*edge, height));
            else
                AddSharpCorner(points, *edge, *previous, height);
        }
        previous = edge;
    }
}

void Frise::AddRoundCorner(FrisePoints& points, const FriseEdge& edge, const FriseEdge& previous, f32 height, f32 smoothness) const
{
    if (!HasSameSize(previous, edge))
    {
        Unk298010(points, previous, edge, 0, NULL, height, height, smoothness);
        return;
    }
    Vec2 center;
    f32 radius;
    if (edge.m_angle > 0.0f)
    {
        center = edge.m_low;
        radius = height;
    }
    else
    {
        center = edge.m_high;
        radius = 1.0f - height;
    }
    f32 angle = AbsSingle(edge.m_angle);
    u32 count = GetCornerCount(angle, smoothness * radius, edge.m_scale);
    f32 cos, sin;
    SinCos(cos, sin, -(angle / f32(count)) * Select(edge.m_angle, 1.0f, -1.0f));
    Vec2 position;
    position = GetEnd(previous, height);
    points.Add(position);
    for (u32 i = 1; i <= count; ++i)
    {
        position = RotateAround(position, center, cos, sin);
        points.Add(position);
    }
}

// A smooth curve from one edge to the next one. It goes near a point between
// them if there is one. Before or after 0 is for only the second or the first
// half
void Frise::Unk298010(FrisePoints& points, const FriseEdge& previous, const FriseEdge& edge, s32 half, const Vec2* between, f32 previousHeight, f32 height, f32 smoothness) const
{
    Vec2 start = GetEnd(previous, previousHeight);
    Vec2 end = GetStart(edge, height);
    Vec2 startDirection = start;
    Vec2 endDirection;
    endDirection = end;
    f32 radius = 0.5f * (height + previousHeight);
    if (edge.m_angle < 0.0f)
    {
        height = 1.0f - height;
        previousHeight = 1.0f - previousHeight;
        radius = 1.0f - radius;
    }
    f32 angle = AbsSingle(edge.m_angle);
    f32 scale = GetBendScale(edge, previous);
    u32 count = Max(u32(2), GetCornerCount(angle, smoothness * radius, scale));
    if (between)
    {
        startDirection = endDirection = *between;
        if (count & 1)
            ++count;
    }
    else
        GetBendDirections(previous, edge, startDirection, endDirection, height, previousHeight);
    u32 middle = 0;
    if (half)
    {
        if (count & 1)
            ++count;
        middle = count >> 1;
    }
    f32 step = 1.0f / f32(count);
    u32 i = 0;
    if (half > 0)
        i = middle;
    else if (half < 0)
        count = middle;
    for (; i <= count; ++i)
    {
        f32 to = f32(i) * step;
        f32 from = 1.0f - to;
        points.Add(start * from * from * from + startDirection * 3.0f * to * from * from + endDirection * 3.0f * to * to * from + end * to * to * to);
    }
}

// Where the line goes around a hole. Returns false if there is none
bbool Frise::AddHolePoints(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, const FriseEdge& previous, bbool isCollision, f32 previousHeight, f32 height) const
{
    if (isCollision)
        return AddCollisionHolePoints(config, points, edge, previous, previousHeight, height);
    return AddPictureHolePoints(config, points, edge, previous, previousHeight, height);
}

bbool Frise::AddPictureHolePoints(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, const FriseEdge& previous, f32 previousHeight, f32 height) const
{
    if (Unk27BF78(edge) && Unk27BF78(previous))
    {
        points.Add(m_points.GetPoints()[edge.m_point].m_position);
        return 1;
    }
    if (Unk27BF78(edge))
    {
        AddHoleStart(config, points, previous, edge.m_point, previousHeight);
        return 1;
    }
    if (Unk27BF78(previous))
    {
        AddHoleEnd(config, points, edge, height);
        return 1;
    }
    return 0;
}

bbool Frise::AddCollisionHolePoints(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, const FriseEdge& previous, f32 previousHeight, f32 height) const
{
    if (IsHole(edge) && IsHole(previous))
    {
        points.Add(m_points.GetPoints()[edge.m_point].m_position);
        return 1;
    }
    if (IsHole(edge))
    {
        AddHoleStart(config, points, previous, edge.m_point, previousHeight);
        return 1;
    }
    if (IsHole(previous))
    {
        AddHoleEnd(config, points, edge, height);
        return 1;
    }
    return 0;
}

// The corner between two runs, which can have different heights
void Frise::Unk2985FC(FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun* previousRun, const FriseEdgeRun& run, bbool isCollision, f32 previousHeight, f32 height, f32 smoothness) const
{
    if (!previousRun)
        return;
    const FriseEdge& edge = edges[run.m_first];
    const FriseEdge& previous = edges[(m_builder->m_edgeCount + (previousRun->m_first + previousRun->m_count) - 1) % m_builder->m_edgeCount];
    if (AddHolePoints(config, points, edge, previous, isCollision, previousHeight, height))
        return;
    if (height == previousHeight)
        AddRoundCorner(points, edge, previous, height, smoothness);
    else
        Unk298010(points, previous, edge, 0, NULL, previousHeight, height, smoothness);
}

void Frise::AddSharpCorner(FrisePoints& points, const FriseEdge& edge, const FriseEdge& previous, f32 height) const
{
    points.Add(GetEnd(previous, height));
    points.Add(GetCorner(edge, height));
    points.Add(GetStart(edge, height));
}

void Frise::Unk298AC0(FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun* previousRun, const FriseEdgeRun& run, bbool isCollision, f32 height, f32 previousHeight) const
{
    if (!previousRun)
        return;
    const FriseEdge& edge = edges[run.m_first];
    const FriseEdge& previous = edges[(m_builder->m_edgeCount + (previousRun->m_first + previousRun->m_count) - 1) % m_builder->m_edgeCount];
    if (AddHolePoints(config, points, edge, previous, isCollision, previousHeight, height))
        return;
    if (height == previousHeight)
        AddSharpCorner(points, edge, previous, height);
    else
    {
        Vec2 end, start, between;
        Unk299000(end, start, between, edge, previous, height, previousHeight);
        points.Add(end);
        points.Add(between);
        points.Add(start);
    }
}

// The middle of the smooth curve
static inline Vec2 GetMiddle(const Vec2& start, const Vec2& end, const Vec2& startDirection, const Vec2& endDirection)
{
    return (start + end + (startDirection + endDirection) * 3.0f) * 0.5f * 0.5f * 0.5f;
}

void Frise::Unk299000(Vec2& end, Vec2& start, Vec2& between, const FriseEdge& edge, const FriseEdge& previous, f32 height, f32 previousHeight) const
{
    end = GetEnd(previous, previousHeight);
    start = GetStart(edge, height);
    Vec2 endDirection;
    endDirection = end;
    Vec2 startDirection;
    startDirection = start;
    if (edge.m_angle < 0.0f)
    {
        height = 1.0f - height;
        previousHeight = 1.0f - previousHeight;
    }
    GetBendDirections(previous, edge, endDirection, startDirection, height, previousHeight);
    between = GetMiddle(end, start, endDirection, startDirection);
}

// The second half of the corner before an edge
void Frise::Unk299144(FrisePoints& points, const FriseEdges& edges, u32 index, f32 height, f32 previousHeight) const
{
    const FriseEdge& previous = edges[(index + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
    const FriseEdge& edge = edges[index];
    Vec2 end;
    end = GetEnd(previous, previousHeight);
    Vec2 start;
    start = GetStart(edge, height);
    Vec2 endDirection;
    endDirection = end;
    Vec2 startDirection;
    startDirection = start;
    if (edge.m_angle < 0.0f)
    {
        height = 1.0f - height;
        previousHeight = 1.0f - previousHeight;
    }
    GetBendDirections(previous, edge, endDirection, startDirection, height, previousHeight);
    points.Add(GetMiddle(end, start, endDirection, startDirection));
    points.Add(start);
}

// The first half of the corner after it
void Frise::Unk299368(FrisePoints& points, const FriseEdges& edges, u32 index, f32 height, f32 nextHeight) const
{
    const FriseEdge& edge = edges[index];
    const FriseEdge& next = edges[(index + 1) % m_builder->m_edgeCount];
    Vec2 end;
    end = GetEnd(edge, height);
    Vec2 start;
    start = GetStart(next, nextHeight);
    Vec2 endDirection;
    endDirection = end;
    Vec2 startDirection;
    startDirection = start;
    if (next.m_angle < 0.0f)
    {
        nextHeight = 1.0f - nextHeight;
        height = 1.0f - height;
    }
    GetBendDirections(edge, next, endDirection, startDirection, nextHeight, height);
    Vec2 middle = GetMiddle(end, start, endDirection, startDirection);
    points.Add(end);
    points.Add(middle);
}

// Moves both points to where a smooth curve between them goes
void Frise::GetBendDirections(const FriseEdge& edge, const FriseEdge& next, Vec2& from, Vec2& to, f32 fromScale, f32 toScale) const
{
    f32 scale = 0.31830987f * AbsSingle(next.m_angle);
    Vec2 fromDirection = edge.m_direction;
    Vec2 toDirection = -next.m_direction;
    if (next.m_angle > 0.0f)
    {
        if (!edge.m_isCut)
        {
            fromDirection = SubtractPairs(edge.m_endHigh, edge.m_startHigh);
            fromDirection.Normalize();
        }
        if (!next.m_isCut)
        {
            toDirection = SubtractPairs(next.m_startHigh, next.m_endHigh);
            toDirection.Normalize();
        }
    }
    else
    {
        if (!edge.m_isCut)
        {
            fromDirection = SubtractPairs(edge.m_endLow, edge.m_startLow);
            fromDirection.Normalize();
        }
        if (!next.m_isCut)
        {
            toDirection = SubtractPairs(next.m_startLow, next.m_endLow);
            toDirection.Normalize();
        }
    }
    from += fromDirection * next.m_startSize * scale * fromScale;
    to += toDirection * edge.m_endSize * scale * toScale;
}

static inline Vec2 GetPointNormal(const PointList::Point& point) { return Vec2(-point.m_direction.m_y, point.m_direction.m_x); }

// Both ends of an edge after a hole
void Frise::AddHoleEnd(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, f32 height) const
{
    const PointList::Point& point = m_points.GetPoints()[edge.m_point];
    Vec2 normal = GetPointNormal(point);
    f32 scale = point.m_scale;
    f32 size = m_builder->m_unk1C.m_x * scale;
    Vec2 position = point.m_position - normal * size * config->m_origin;
    points.Add(position);
    position += normal * size * height;
    points.Add(position);
}

// Both ends of an edge before one
void Frise::AddHoleStart(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, u32 index, f32 height) const
{
    const PointList::Point& edgePoint = m_points.GetPoints()[edge.m_point];
    const PointList::Point& point = m_points.GetPoints()[index];
    Vec2 normal = GetPointNormal(edgePoint);
    f32 scale = point.m_scale;
    f32 size = m_builder->m_unk1C.m_x * scale;
    Vec2 low = point.m_position - normal * size * config->m_origin;
    Vec2 high = low + normal * size * height;
    points.Add(high);
    points.Add(low);
}

// Where the line starts
void Frise::Unk299A74(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, f32 height) const
{
    const PointList::Point& point = m_points.GetPoints()[edge.m_point];
    Vec2 normal = GetPointNormal(point);
    f32 scale = point.m_scale;
    f32 size = m_builder->m_unk1C.m_x * scale;
    Vec2 low = point.m_position - normal * size * config->m_origin;
    points.Add(low + normal * size * height);
}

// Where it ends
void Frise::Unk299B5C(FriseConfig* config, FrisePoints& points, const FriseEdge& edge, u32 index, f32 height) const
{
    const PointList::Point& edgePoint = m_points.GetPoints()[edge.m_point];
    const PointList::Point& point = m_points.GetPoints()[index];
    Vec2 normal = GetPointNormal(edgePoint);
    f32 scale = point.m_scale;
    f32 size = m_builder->m_unk1C.m_x * scale;
    Vec2 low = point.m_position - normal * size * config->m_origin;
    points.Add(low + normal * size * height);
}

// The mesh over the other ones
void Frise::Unk299C4C(FriseEdges& edges)
{
    FriseConfig* config = GetConfig();
    if (!config || !m_builder->m_unk34_5)
        return;
    s32 index = FindTexture(config);
    if (index == -1)
        return;
    FriseConfig::Texture& texture = config->m_textures[index];
    if (texture.GetPath().IsDefault())
        return;
    MakeEdges(edges);
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    AddOverlay(config, texture, edges);
    Unk2941A8(index);
}

}  // namespace engine
