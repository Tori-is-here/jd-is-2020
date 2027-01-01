#include "Frise.h"

#include <math.h>

namespace engine {

// This kind has other pictures at each side of a shape, and one that lies over
// each joint between two of them

// The directions that belong to a side
static FriseSideRange s_sideRanges[5] = {
    FriseSideRange(-0.7853982f, 0.7853982f, 0),
    FriseSideRange(-2.3561945f, -0.7853982f, 1),
    FriseSideRange(0.7853982f, 2.3561945f, 2),
    FriseSideRange(2.3561945f, 3.1415927f, 3),
    FriseSideRange(-3.1415927f, -2.3561945f, 3),
};

static FriseJointTexture s_sideTextures[FriseSide_Count] = {
    FriseJointTexture(0.5f, 0.0f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f), Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f),
        Vec2(0.0f, 1.0f), Vec2(0.0f, 0.5f), Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f),
        Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f), Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f), Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f),
        Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f), Vec2(1.0f, 1.0f), Vec2(1.0f, 0.5f)),
    FriseJointTexture(0.5f, 0.0f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f), Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f),
        Vec2(0.0f, 1.0f), Vec2(0.0f, 0.5f), Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f),
        Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f), Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f), Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f),
        Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f), Vec2(1.0f, 1.0f), Vec2(1.0f, 0.5f)),
    FriseJointTexture(0.5f, 0.0f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f), Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f),
        Vec2(0.0f, 1.0f), Vec2(0.0f, 0.5f), Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f),
        Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f), Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f), Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f),
        Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f), Vec2(1.0f, 1.0f), Vec2(1.0f, 0.5f)),
    FriseJointTexture(0.5f, 0.0f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f), Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f),
        Vec2(0.0f, 1.0f), Vec2(0.0f, 0.5f), Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f),
        Vec2(0.125f, 1.0f), Vec2(0.125f, 0.5f), Vec2(0.25f, 1.0f), Vec2(0.25f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(0.5f, 0.5f), Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f),
        Vec2(0.75f, 1.0f), Vec2(0.75f, 0.5f), Vec2(1.0f, 1.0f), Vec2(1.0f, 0.5f)),
};

// The first texture of the line that is being made
static s32 s_texture;

void Frise::Unk28BBAC(FriseEdges& edges, FriseEdgeRuns& runs)
{
    MakeEdges(edges);
    if (!m_points.IsLoop())
    {
        f32 start = m_unk144 ? 0.5f : 0.25f;
        f32 end = m_unk148 ? 0.5f : 0.25f;
        ShortenEnds(edges, m_builder->m_unk1C.m_x * start, m_builder->m_unk1C.m_x * end);
    }
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!MakeJointRuns(edges, runs))
        return;
    MakeJointGaps(edges, runs);
    Unk29B754(edges, runs);
    AddJoints(edges, runs, s_sideTextures);
}

// Makes room for the picture over the joint at one end of an edge
void Frise::ShortenForJoint(FriseConfig* config, FriseEdge& edge, bbool isStart, bbool isOnly, const FriseEdge* next)
{
    if (edge.m_isCut)
    {
        edge.m_isCut = 0;
        if (isOnly)
        {
            edge.m_startSize = edge.m_scale * m_builder->m_unk1C.m_x;
            if (next)
                edge.m_endSize = next->m_scale * m_builder->m_unk1C.m_x;
        }
        SetCorners(config, edge);
    }
    f32 length = SquareRoot(GetSquaredLength(edge.m_vector));
    if (length > 0.0f)
    {
        if (isStart)
            edge.m_from = edge.m_startSize * config->m_jointGap / length;
        else
            edge.m_to = 1.0f - edge.m_endSize * config->m_jointGap / length;
    }
    edge.m_length = LimitBelow(0.0f, length * (edge.m_to - edge.m_from));
}

inline const FriseEdge* Frise::FindEdgeAfter(const FriseEdges& edges, const FriseEdgeRun& run, bbool isOnly) const
{
    const FriseEdge* result = NULL;
    if (isOnly && (run.m_first < m_builder->m_edgeCount - 1 || m_points.IsLoop()))
        result = &edges[(run.m_first + 1) % m_builder->m_edgeCount];
    return result;
}

void Frise::MakeJointGaps(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    u32 i = 0;
    u32 last = runs.size() - 1;
    if (!m_points.IsLoop())
    {
        // There is no joint at the ends of the line
        if (last)
        {
            {
                const FriseEdgeRun& run = runs[0];
                FriseEdge& edge = edges[(run.m_first + run.m_count + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
                Vec2 end = edge.m_normal * edge.m_endSize;
                const FriseEdge* next = NULL;
                bbool isOnly = run.m_count == 1;
                if (isOnly && (run.m_first < m_builder->m_edgeCount - 1 || m_points.IsLoop()))
                    next = &edges[(run.m_first + 1) % m_builder->m_edgeCount];
                ShortenForJoint(config, edge, 0, isOnly, next);
                edge.m_endLow = edge.m_position + edge.m_vector - end * config->m_origin + -edge.m_direction * (edge.m_endSize) * config->m_jointGap;
                edge.m_endHigh = edge.m_endLow + end;
            }
            {
                const FriseEdgeRun& run = runs[last];
                FriseEdge& edge = edges[run.m_first];
                Vec2 start = edge.m_normal * edge.m_startSize;
                const FriseEdge* next = NULL;
                bbool isOnly = run.m_count == 1;
                if (isOnly && (run.m_first < m_builder->m_edgeCount - 1 || m_points.IsLoop()))
                    next = &edges[(run.m_first + 1) % m_builder->m_edgeCount];
                ShortenForJoint(config, edge, 1, isOnly, next);
                edge.m_startLow = edge.m_position - start * config->m_origin + edge.m_direction * edge.m_startSize * config->m_jointGap;
                edge.m_startHigh = edge.m_startLow + start;
            }
        }
        i = 1;
        if (last)
            --last;
    }
    for (; i <= last; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        {
            FriseEdge& edge = edges[run.m_first];
            Vec2 start = edge.m_normal * edge.m_startSize;
            bbool isOnly = run.m_count == 1;
            const FriseEdge* next = NULL;
            if (isOnly && (run.m_first < m_builder->m_edgeCount - 1 || m_points.IsLoop()))
                next = &edges[(run.m_first + 1) % m_builder->m_edgeCount];
            ShortenForJoint(config, edge, 1, isOnly, next);
            edge.m_startLow = edge.m_position - start * config->m_origin + edge.m_direction * edge.m_startSize * config->m_jointGap;
            edge.m_startHigh = edge.m_startLow + start;
        }
        {
            FriseEdge& edge = edges[(m_builder->m_edgeCount + (run.m_first + run.m_count - 1)) % m_builder->m_edgeCount];
            Vec2 end = edge.m_normal * edge.m_endSize;
            const FriseEdge* next = NULL;
            bbool isOnly = run.m_count == 1;
            if (isOnly && (run.m_first < m_builder->m_edgeCount - 1 || m_points.IsLoop()))
                next = &edges[(run.m_first + 1) % m_builder->m_edgeCount];
            ShortenForJoint(config, edge, 0, isOnly, next);
            edge.m_endLow = edge.m_position + edge.m_vector - end * config->m_origin + -edge.m_direction * (edge.m_endSize) * config->m_jointGap;
            edge.m_endHigh = edge.m_endLow + end;
        }
    }
}

inline u32 Frise::GetJointSide(const Vec2& direction) const
{
    switch (m_mode)
    {
    case Mode_Unk0:
    case Mode_Unk1:
    case Mode_Unk2:
    case Mode_Unk3:
        return m_mode;
    }
    f32 angle = atan2f(direction.m_y, direction.m_x);
    for (u32 i = 0; i < 5; ++i)
    {
        if (angle >= s_sideRanges[i].m_from && angle <= s_sideRanges[i].m_to)
            return s_sideRanges[i].m_side;
    }
    return 0;
}

// The first edge of a loop that is at another side than the one before
inline u32 Frise::FindFirstJointSide(const FriseEdges& edges) const
{
    if (!m_points.IsLoop() || m_mode == Mode_Unk5)
        return 0;
    u32 side = GetJointSide(edges[0].m_direction);
    for (u32 i = 1; i < m_builder->m_edgeCount; ++i)
    {
        if (side != GetJointSide(edges[i].m_direction))
            return i;
    }
    return 0;
}

bbool Frise::MakeJointRuns(const FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    runs.Reserve(m_builder->m_edgeCount);
    FriseEdgeRun run;
    run.m_count = m_builder->m_edgeCount;
    run.m_texture = FindTexture(config);
    s_texture = run.m_texture;
    if (run.m_texture == -1)
    {
        runs.push_back(run);
        return 0;
    }

    u32 side, count, index;
    index = FindFirstJointSide(edges);
    side = GetJointSide(edges[index].m_direction);
    for (count = 0; count < m_builder->m_edgeCount;)
    {
        run.m_first = index;
        run.m_side = side;
        s32 texture = config->m_sideTextures[run.m_side];
        if (texture != -1)
            run.m_texture = texture;
        else
            run.m_texture = s_texture;
        run.m_count = 1;
        ++count;
        ++index;
        while (count < m_builder->m_edgeCount)
        {
            index %= m_builder->m_edgeCount;
            const FriseEdge& edge = edges[index];
            side = GetJointSide(edge.m_direction);
            f32 angle = config->m_jointAngle.m_radians;
            if (angle > 0.0f)
            {
                if (AbsSingle(edge.m_angle) > angle)
                    break;
            }
            else if (run.m_side != side || m_mode == Mode_Unk5)
            {
                break;
            }
            ++run.m_count;
            ++count;
            ++index;
        }
        runs.push_back(run);
    }
    return 1;
}

// The corners of the picture at an end of a run
static inline void PlaceEndPicture(Vec2* positions, const Vec2& direction, const Vec2& low, const Vec2& high, f32 size, f32 width, const Vec2& scale)
{
    Vec2 normal = GetNormal(direction);
    Vec2 center = AddPairs(low, high) * 0.5f;
    Vec2 corner = AddEach(high, direction * size * width * scale.m_x + normal * size * 0.5f * (scale.m_y - 1.0f));
    corner = corner - center;
    f32 distance = Dot(corner, normal);
    positions[0] = center - corner;
    positions[3] = AddPairs(center, corner);
    Vec2 across = normal * (2.0f * distance);
    Vec2 first = positions[0] + across;
    Vec2 second = SubtractPairs(positions[3], across);
    positions[1] = first;
    positions[2] = second;
}

inline void Frise::AddJointStart(Vector<u16>& indices, const FriseEdges& edges, const FriseEdgeRun& run, Vec2* positions, const u32* colors, FriseJointTexture* textures)
{
    const FriseEdge& edge = edges[run.m_first];
    PlaceEndPicture(positions, edge.m_direction, edge.m_startLow, edge.m_startHigh, edge.m_startSize, 0.5f, Vec2::c_one);
    AddStillQuad(indices, positions, textures[run.m_side].m_jointStart, colors, 1, NULL);
}

inline void Frise::AddJointEnd(Vector<u16>& indices, const FriseEdges& edges, const FriseEdgeRun& run, Vec2* positions, const u32* colors, FriseJointTexture* textures)
{
    const FriseEdge& edge = edges[(m_builder->m_edgeCount + run.m_first + run.m_count - 1) % m_builder->m_edgeCount];
    PlaceEndPicture(positions, edge.m_direction, edge.m_endLow, edge.m_endHigh, edge.m_endSize, 0.5f, Vec2::c_one);
    AddStillQuad(indices, positions, textures[run.m_side].m_jointEnd, colors, 1, NULL);
}

#pragma push
#pragma inline_max_size(1000)
// Makes the triangles of all runs, and the pictures at their ends and over the
// joints
void Frise::AddJoints(const FriseEdges& edges, FriseEdgeRuns& runs, FriseJointTexture* textures)
{
    FriseConfig* config = GetConfig();
    u16 firstHigh = 0, firstLow = 0;
    u32 startLow, startHigh, endHigh, endLow;
    FriseConfig::Texture& texture = config->m_textures[s_texture];
    Unk28FB64(texture, startHigh, startLow, endHigh, endLow, 0);
    Vec2 highPosition;
    highPosition = Vec2::c_zero;
    FriseIndices& list = m_geometry.m_stillIndices[s_texture];
    u32 count = runs.size();
    u32 number = 0;
    u32 first = 1;
    for (u32 i = 0; i < count; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        highPosition.m_y = textures[run.m_side].m_end;
        Vec2 lowPosition(highPosition.m_x, textures[run.m_side].m_start);
        Unk296C28(config, edges, run, list.m_indices, startHigh, startLow, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC * textures[run.m_side].m_direction);
    }

    Vec2 positions[4];
    Vec2 corners[4];
    if (!m_points.IsLoop())
    {
        u32 colors[4];
        if (!Unk27BF78(edges[0]))
        {
            const FriseEdgeRun& run = runs[0];
            const Vec2* texturePositions;
            f32 width;
            if (m_unk144)
            {
                width = 0.5f;
                texturePositions = textures[run.m_side].m_jointStart;
            }
            else
            {
                width = 0.25f;
                texturePositions = textures[run.m_side].m_lineStart;
            }
            GetStartColors(colors, startLow, startHigh, endLow, endHigh);
            const FriseEdge& edge = edges[run.m_first];
            PlaceEndPicture(positions, edge.m_direction, edge.m_startLow, edge.m_startHigh, edge.m_startSize, width, config->m_endScale);
            AddStillQuad(list.m_indices, positions, texturePositions, colors, 1, NULL);
        }
        if (!Unk27BF78(edges[m_builder->m_edgeCount - 1]))
        {
            const FriseEdgeRun& run = runs[count - 1];
            const Vec2* texturePositions;
            f32 width;
            if (m_unk148)
            {
                width = 0.5f;
                texturePositions = textures[run.m_side].m_jointEnd;
            }
            else
            {
                width = 0.25f;
                texturePositions = textures[run.m_side].m_lineEnd;
            }
            const FriseEdge& edge = edges[(m_builder->m_edgeCount + run.m_first + run.m_count - 1) % m_builder->m_edgeCount];
            PlaceEndPicture(positions, edge.m_direction, edge.m_endLow, edge.m_endHigh, edge.m_endSize, width, config->m_endScale);
            GetEndColors(colors, startLow, startHigh, endLow, endHigh);
            AddStillQuad(list.m_indices, positions, texturePositions, colors, 1, NULL);
        }
    }
    else
    {
        first = 0;
    }

        u32 colors[4];
    colors[0] = colors[2] = startLow;
    colors[1] = colors[3] = startHigh;
    for (u32 i = first; i < count; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        const FriseEdgeRun& previousRun = runs[(i + count - 1) % count];
        ++number;
        const FriseEdge& edge = edges[run.m_first];
        const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
        // The pictures overlap each other in turn
        if (number & 1)
        {
            if (!Unk27BF78(previous))
                AddJointEnd(list.m_indices, edges, previousRun, corners, colors, textures);
            if (!Unk27BF78(edge))
                AddJointStart(list.m_indices, edges, run, corners, colors, textures);
        }
        else
        {
            if (!Unk27BF78(edge))
                AddJointStart(list.m_indices, edges, run, corners, colors, textures);
            if (!Unk27BF78(previous))
                AddJointEnd(list.m_indices, edges, previousRun, corners, colors, textures);
        }
        if (!Unk27BF78(edge) || !Unk27BF78(previous))
        {
            f32 size = 0.5f * edge.m_startSize * config->m_jointScale;
            Vec2 offset0(-size, -size);
            Vec2 offset1(-size, size);
            Vec2 offset2(size, -size);
            Vec2 offset3(size, size);
            if (config->m_areJointsTurned)
            {
                f32 angle = engine::GetAngle(edge.m_bend) - 1.5707964f;
                Vec2 direction;
                SinCos(direction.m_x, direction.m_y, angle);
                offset0 = Rotate(offset0, direction);
                offset1 = Rotate(offset1, direction);
                offset2 = Rotate(offset2, direction);
                offset3 = Rotate(offset3, direction);
            }
            Vec2 center;
            GetJointPosition(edge, center);
            corners[0] = center + offset0;
            corners[1] = center + offset1;
            corners[2] = center + offset2;
            corners[3] = center + offset3;
            AddStillQuad(list.m_indices, corners, textures[run.m_side].m_joint, colors, 0, NULL);
        }
    }
}

#pragma pop

void Frise::GetJointPosition(const FriseEdge& edge, Vec2& position) const { position = edge.m_position; }

void Frise::Unk28D350(FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (!FindLines(edges, runs, lines))
        return;
    MakeJointLines(edges, runs, lines);
    CloseLines();
}

void Frise::MakeJointLines(const FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    FriseConfig* config = GetConfig();
    u32 runCount = runs.size();
    u32 count = lines.size();
    FrisePoints points;
    points.Reserve((m_builder->m_edgeCount + 1) * 3);
    const FriseEdgeRun* previous = NULL;
    f32 previousHeight = -1.0f;
    for (u32 i = 0; i < count; ++i)
    {
        const FriseCollisionRun& line = lines[i];
        const FriseEdgeRun& firstRun = runs[line.m_run];
        f32 height = GetCollisionHeight(config, firstRun, line);
        const Path* material = GetCollisionMaterial(config, firstRun.m_texture);
        FriseMaterialRanges ranges;
        FriseMaterialRange range;
        range.m_first = 0;
        if (material)
            range.m_material = *material;
        u32 offset = line.m_offset;
        if (firstRun.m_texture != -1 && -1.0f != line.m_previousHeight)
        {
            bbool isDone = 0;
            if (line.m_run || m_points.IsLoop())
            {
                const FriseEdgeRun& last = runs[(line.m_run + runCount - 1) % runCount];
                const FriseEdge& edge = edges[(m_builder->m_edgeCount + last.m_first + last.m_count - 1) % m_builder->m_edgeCount];
                if (IsHole(edge) && Unk27BF78(edge))
                {
                    isDone = 1;
                    Unk299A74(config, points, edges[firstRun.m_first], height);
                }
            }
            if (!isDone)
                AddJointPoints(config, points, edges, firstRun, line, 1, height, line.m_previousHeight);
        }
        else
        {
            AddFirstPoints(config, edges, points, edges[line.m_edge], line.m_edge, line, height);
        }
        for (u32 j = 0; j < line.m_runCount; ++j)
        {
            const FriseEdgeRun& run = runs[(j + line.m_run) % runCount];
            height = GetCollisionHeight(config, run, line);
            if (previous)
                AddJointPoints(config, points, edges, run, line, -1, height, previousHeight);
            u32 rest = 0;
            if (j == line.m_runCount - 1)
                rest = line.m_rest;
            if (config->m_collision.m_unk24)
                Unk297A64(config, points, edges, run, offset, rest, 1, height, config->m_collision.m_unk28);
            else
                Unk297C28(config, points, edges, run, offset, rest, 1, height);
            previousHeight = height;
            previous = &run;
            offset = 0;
        }
        const FriseEdgeRun& nextRun = runs[(line.m_run + line.m_runCount) % runCount];
        if (nextRun.m_texture != -1 && -1.0f != line.m_nextHeight)
        {
            const FriseEdge& edge = edges[nextRun.m_first];
            const FriseEdge& last = edges[(nextRun.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
            if (IsHole(edge) && Unk27BF78(edge))
                Unk299B5C(config, points, last, edge.m_point, height);
            else
                AddJointPoints(config, points, edges, nextRun, line, 0, height, line.m_nextHeight);
        }
        else
        {
            AddLastPoints(config, points, edges, (line.m_edge + line.m_edgeCount + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount, line, height);
        }
        range.m_end = points.GetSize();
        ranges.push_back(range);
        FillLine(config, points, ranges, line);
        points.Clear();
        previous = NULL;
    }
}

// The corner of a collision line at a joint
void Frise::AddJointPoints(FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRun& run, const FriseCollisionRun& line, u32 unk, f32 height, f32 previousHeight) const
{
    const FriseEdge& edge = edges[run.m_first];
    const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
    Vec2 position = edge.m_position;
    if ((edge.m_angle >= 0.0f && height >= 0.5f) || (edge.m_angle < 0.0f && height < 0.5f))
    {
        f32 size = edge.m_startSize;
        Vec2 before = position + previous.m_normal * size * (previousHeight - 0.5f);
        Vec2 middle = position + edge.m_bend * size * (0.5f * (height + previousHeight) - 0.5f);
        Vec2 after = position + edge.m_normal * size * (height - 0.5f);
        if (unk == 1)
        {
            points.Add(middle);
            points.Add(after);
        }
        else if (unk == 0)
        {
            points.Add(before);
            points.Add(middle);
        }
        else
        {
            points.Add(before);
            points.Add(middle);
            points.Add(after);
        }
    }
    else
    {
        Vec2 result;
        if (IntersectLines(GetStart(previous, previousHeight), GetEnd(previous, previousHeight), GetStart(edge, height), GetEnd(edge, height), result) > 0)
            points.Add(result);
    }
}

}  // namespace engine
