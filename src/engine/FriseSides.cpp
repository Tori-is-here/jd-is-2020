#include "Frise.h"

#include <math.h>

namespace engine {

// This kind has other pictures at each side of a shape: above, below, and at the
// left and right ones

// Where the pictures of the bends at both ends of a line start and end
static Vec2 s_endScales[FriseSide_Count] = {Vec2(0.0f, 1.0f), Vec2(1.0f, 0.0f), Vec2(1.0f, 0.0f), Vec2(0.0f, 1.0f)};

// The directions that belong to a side
static FriseSideRange s_sideRanges[5] = {
    FriseSideRange(-0.7853982f, 0.7853982f, 0),
    FriseSideRange(-2.3561945f, -0.7853982f, 1),
    FriseSideRange(0.7853982f, 2.3561945f, 2),
    FriseSideRange(2.3561945f, 3.1415927f, 3),
    FriseSideRange(-3.1415927f, -2.3561945f, 3),
};

static FriseSideTexture s_sideTextures[FriseSide_Count] = {
    FriseSideTexture(0.125f, 0.0f, 1.0f,
        Vec2(0.0f, 0.625f), Vec2(0.0f, 0.5f), Vec2(0.25f, 0.625f), Vec2(0.25f, 0.5f), Vec2(1.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.25f, 0.625f), Vec2(0.5f, 0.75f), Vec2(0.5f, 0.625f), Vec2(1.0f, 0.0f)),
    FriseSideTexture(0.25f, 0.125f, 1.0f,
        Vec2(0.25f, 0.5f), Vec2(0.5f, 0.5f), Vec2(0.25f, 0.625f), Vec2(0.5f, 0.625f), Vec2(1.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.5f, 0.75f), Vec2(0.25f, 0.875f), Vec2(0.5f, 0.875f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.25f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.0f, 1.0f), Vec2(0.25f, 0.875f), Vec2(0.0f, 0.875f), Vec2(0.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.0f, 0.75f), Vec2(0.25f, 0.625f), Vec2(0.0f, 0.625f), Vec2(1.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.5f, -1.0f,
        Vec2(0.5f, 0.875f), Vec2(0.5f, 1.0f), Vec2(0.25f, 0.875f), Vec2(0.25f, 1.0f), Vec2(0.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.25f, 0.875f), Vec2(0.0f, 0.75f), Vec2(0.0f, 0.875f), Vec2(0.0f, 0.0f)),
};
static FriseSideTexture s_flippedSideTextures[FriseSide_Count] = {
    FriseSideTexture(0.125f, 0.0f, 1.0f,
        Vec2(0.5f, 0.625f), Vec2(0.5f, 0.5f), Vec2(0.25f, 0.625f), Vec2(0.25f, 0.5f), Vec2(1.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.25f, 0.625f), Vec2(0.0f, 0.75f), Vec2(0.0f, 0.625f), Vec2(1.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.25f, 1.0f,
        Vec2(0.25f, 0.5f), Vec2(0.0f, 0.5f), Vec2(0.25f, 0.625f), Vec2(0.0f, 0.625f), Vec2(1.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.0f, 0.75f), Vec2(0.25f, 0.875f), Vec2(0.0f, 0.875f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.25f, 0.125f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.5f, 1.0f), Vec2(0.25f, 0.875f), Vec2(0.5f, 0.875f), Vec2(0.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.5f, 0.75f), Vec2(0.25f, 0.625f), Vec2(0.5f, 0.625f), Vec2(1.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.5f, -1.0f,
        Vec2(0.0f, 0.875f), Vec2(0.0f, 1.0f), Vec2(0.25f, 0.875f), Vec2(0.25f, 1.0f), Vec2(0.0f, 0.0f),
        Vec2(0.25f, 0.75f), Vec2(0.25f, 0.875f), Vec2(0.5f, 0.75f), Vec2(0.5f, 0.875f), Vec2(0.0f, 0.0f)),
};

// The first texture of the line that is being made
static s32 s_texture;

// The side at a corner between two other ones
static u32 s_leftCorners[FriseSide_Count] = {2, 0, 3, 1};
static u32 s_rightCorners[FriseSide_Count] = {1, 3, 0, 2};
// The side after another one
static u32 s_leftSides[FriseSide_Count] = {1, 3, 0, 2};
static u32 s_rightSides[FriseSide_Count] = {2, 0, 3, 1};

void Frise::UpdateSides() const
{
    f32 angle = GetConfig()->m_unk104;
    if (angle == s_sideRanges[0].m_to)
        return;
    f32 rest = 1.5707964f - angle;
    s_sideRanges[0].m_from = -angle;
    s_sideRanges[0].m_to = angle;
    s_sideRanges[1].m_from = -1.5707964f - rest;
    s_sideRanges[1].m_to = -angle;
    s_sideRanges[2].m_from = angle;
    s_sideRanges[2].m_to = 1.5707964f + rest;
    s_sideRanges[3].m_from = 1.5707964f + rest;
    s_sideRanges[4].m_to = -1.5707964f - rest;
}

void Frise::Unk27E454(FriseEdges& edges, FriseEdgeRuns& runs)
{
    MakeEdges(edges);
    m_builder->m_unk8 = 0.25f;
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    UpdateSides();
    if (!MakeSideRuns(edges, runs))
        return;
    Unk29B6CC(edges, runs);
    AddSides(edges, runs, m_builder->m_unk34_3 ? s_flippedSideTextures : s_sideTextures);
}

inline f32 GetLarger(const f32& a, const f32& b) { return Max(a, b); }

// An edge that is put between two others where they meet
FriseEdge Frise::MakeCorner(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previousIndex) const
{
    FriseEdge& edge = edges[index];
    FriseEdge& previous = edges[previousIndex];
    f32 size = edge.m_startSize * AbsSingle(edge.m_angle) * 0.3183099f;
    if (edge.m_angle < 0.0f)
        size *= GetLarger(0.001f, 1.0f - config->m_origin);
    else
        size *= GetLarger(0.001f, config->m_origin);
    Vec2 position(edge.m_position), start, end;
    end = position;
    Vec2 half = GetNormal(edge.m_bend) * size;
    if (index == 0)
    {
        half *= 2.0f;
        start = position + half;
    }
    else
    {
        end -= half;
        start = position + half;
    }

    FriseEdge result;
    result.m_position = start;
    result.m_flags = edge.m_flags;
    result.m_point = edge.m_point;
    result.m_isCut = 1;
    CopySizes(result, previous, edge);
    SetEdgeVector(result, end - start);

    Vec2 next = edge.m_position + edge.m_vector;
    edge.m_position = end;
    SetEdgeVector(edge, next - end);
    SetEdgeVector(previous, start - previous.m_position);
    return result;
}

// If the sides before and after an edge are opposite, adds one between them
bbool Frise::Unk27E7E0(FriseEdges& edges, const FriseConfig* config, u32 index, u32 previousIndex)
{
    if (m_mode != Mode_Unk4)
        return 0;
    FriseEdge& edge = edges[index];
    FriseEdge& previous = edges[previousIndex];
    u32 side = GetSide(edge.m_direction);
    u32 previousSide = GetSide(previous.m_direction);
    if (previousSide == side)
        return 0;
    u32 cornerSide;
    if (edge.m_angle > 0.0f)
    {
        cornerSide = s_leftCorners[side];
        if (previousSide == cornerSide)
            return 0;
    }
    else
    {
        cornerSide = s_rightCorners[side];
        if (previousSide == cornerSide)
            return 0;
    }

    FriseEdge oldEdge(edge);
    FriseEdge oldPrevious(previous);
    FriseEdge corner = MakeCorner(edges, config, index, previousIndex);
    if (corner.m_direction == Vec2::c_zero || edge.m_direction == Vec2::c_zero || previous.m_direction == Vec2::c_zero
        || cornerSide != GetSide(corner.m_direction) || side != GetSide(edge.m_direction)
        || previousSide != GetSide(previous.m_direction))
    {
        edge = oldEdge;
        previous = oldPrevious;
        return 0;
    }
    InsertEdge(edges, corner, index);
    return 1;
}

u32 Frise::GetSide(const Vec2& direction) const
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
inline u32 Frise::FindFirstSide(const FriseEdges& edges) const
{
    if (!m_points.IsLoop() || m_mode == Mode_Unk5)
        return 0;
    u32 side = GetSide(edges[0].m_direction);
    for (u32 i = 1; i < m_builder->m_edgeCount; ++i)
    {
        const Vec2& direction = edges[i].m_direction;
        if (side != GetSide(direction))
            return i;
    }
    return 0;
}

bbool Frise::MakeSideRuns(const FriseEdges& edges, FriseEdgeRuns& runs)
{
    const FriseConfig* config = GetConfig();
    if (!config)
        return 0;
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
    index = FindFirstSide(edges);
    side = GetSide(edges[index].m_direction);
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
        if (m_mode == Mode_Unk5)
        {
            index %= m_builder->m_edgeCount;
            if (edges[index].m_angle > 0.0f)
                side = s_leftSides[side];
            else
                side = s_rightSides[side];
        }
        else if (!Unk27BF78(edges[run.m_first]))
        {
            while (count < m_builder->m_edgeCount)
            {
                index %= m_builder->m_edgeCount;
                const FriseEdge& edge = edges[index];
                if (Unk27BF78(edge))
                    break;
                side = GetSide(edge.m_direction);
                if (run.m_side != side)
                    break;
                ++run.m_count;
                ++count;
                ++index;
            }
        }
        else
        {
            index %= m_builder->m_edgeCount;
            side = GetSide(edges[index].m_direction);
        }
        runs.push_back(run);
    }
    return 1;
}

// Makes the triangles of all runs, and those of the bends between them
void Frise::AddSides(const FriseEdges& edges, const FriseEdgeRuns& runs, FriseSideTexture* textures)
{
    const FriseConfig* config = GetConfig();
    u32 count;
    u16 firstHigh = 0, firstLow = 0;
    textures[0].m_right.m_repeat.m_y = 0.0f;
    textures[0].m_left.m_repeat.m_y = 0.0f;
    textures[1].m_left.m_repeat.m_y = 0.0f;
    textures[2].m_right.m_repeat.m_y = 0.0f;
    count = runs.size();

    u32 low, high;
    GetColors(config->m_textures[s_texture], high, low);
    u32 endLow = 0, endHigh = 0;
    bbool hasEnd = 0;
    bbool isAfterEnd = 0;
    if (config->m_unk290 != -1)
    {
        const FriseConfig::Texture& texture = config->m_textures[config->m_unk290];
        if (!texture.GetPath().IsDefault())
        {
            hasEnd = 1;
            GetColors(texture, endHigh, endLow);
            if (m_points.IsLoop() && count > 1 && Unk27BFA8(runs[count - 1], edges))
                isAfterEnd = 1;
        }
    }

    for (u32 i = 0; i < count; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        const FriseEdge& edge = edges[run.m_first];
        s32 texture = s_texture;
        s32 bendTexture = texture;
        u32 runLow = low, runHigh = high;
        u32 bendLow = runLow, bendHigh = runHigh;
        f32 position = -1.0f;
        if (hasEnd)
        {
            if (Unk27BFA8(run, edges))
            {
                texture = config->m_unk290;
                runLow = endLow;
                runHigh = endHigh;
                bendTexture = texture;
                bendLow = runLow;
                bendHigh = runHigh;
                isAfterEnd = 1;
                position = s_endScales[run.m_side].m_x;
            }
            else if (isAfterEnd)
            {
                bendTexture = config->m_unk290;
                bendLow = endLow;
                bendHigh = endHigh;
                position = s_endScales[run.m_side].m_y;
                isAfterEnd = 0;
            }
        }
        if (0.0f != edge.m_angle && !Unk27BF78(edge))
        {
            const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
            if (!Unk27BF78(previous))
            {
                if (edge.m_angle > 0.0f)
                    AddBend(config, m_geometry.m_stillIndices[bendTexture].m_indices, edge, previous, textures[run.m_side].m_left, bendHigh, bendLow, position, 1);
                else
                    AddBend(config, m_geometry.m_stillIndices[bendTexture].m_indices, edge, previous, textures[run.m_side].m_right, bendHigh, bendLow, position, 0);
            }
        }
        f32 end = textures[run.m_side].m_end;
        Vec2 highPosition(Unk29B348(), end);
        Vec2 lowPosition(highPosition.m_x, textures[run.m_side].m_start);
        Unk296C28(config, edges, run, m_geometry.m_stillIndices[texture].m_indices, runHigh, runLow, runHigh, runLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC * textures[run.m_side].m_direction);
    }
}

#pragma inline_depth(9)
// The quad that fills the space between two edges
void Frise::AddBend(const FriseConfig* config, Vector<u16>& indices, const FriseEdge& edge, const FriseEdge& previous, FriseBendTexture& texture, u32 high, u32 low, f32 position, bbool isLeft)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    u32 size = vertices.size();
    vertices.resize(size + 4);
    u16 first = size;
    u16 second = first + 1;
    Vec2 offset = Vec2::c_zero;
    if (-1.0f != position)
    {
        offset.m_x = 0.5f * position;
    }
    else if (0.0f != texture.m_repeat.m_x)
    {
        offset.m_x = 0.5f * texture.m_repeat.m_y;
        texture.m_repeat.m_y = Modulo(texture.m_repeat.m_x + texture.m_repeat.m_y, 2.0f);
    }

    const Vec2 *end, *start;
    f32 depths[4];
    if (edge.m_angle > 0.0f)
    {
        start = &previous.m_endHigh;
        end = &edge.m_high;
        depths[0] = m_builder->m_unk24;
        depths[1] = m_builder->m_unk24;
        depths[2] = m_builder->m_unk28;
        depths[3] = m_builder->m_unk24;
    }
    else
    {
        start = &edge.m_low;
        end = &previous.m_endLow;
        depths[0] = m_builder->m_unk28;
        depths[1] = m_builder->m_unk28;
        depths[2] = m_builder->m_unk28;
        depths[3] = m_builder->m_unk24;
    }
    SerializedVertex& vertex0 = vertices[first];
    vertex0.m_position.m_x = start->m_x;
    vertex0.m_position.m_y = start->m_y;
    vertex0.m_position.m_z = depths[0];
    vertex0.m_texturePosition = texture.m_corner0 + offset;
    SerializedVertex& vertex1 = vertices[second];
    vertex1.m_position.m_x = end->m_x;
    vertex1.m_position.m_y = end->m_y;
    vertex1.m_position.m_z = depths[1];
    vertex1.m_texturePosition = texture.m_corner1 + offset;
    SerializedVertex& vertex2 = vertices[first + 2];
    vertex2.m_position.m_x = edge.m_startLow.m_x;
    vertex2.m_position.m_y = edge.m_startLow.m_y;
    vertex2.m_position.m_z = depths[2];
    vertex2.m_texturePosition = texture.m_corner2 + offset;
    SerializedVertex& vertex3 = vertices[second + 2];
    vertex3.m_position.m_x = edge.m_startHigh.m_x;
    vertex3.m_position.m_y = edge.m_startHigh.m_y;
    vertex3.m_position.m_z = depths[3];
    vertex3.m_texturePosition = texture.m_corner3 + offset;
    if (edge.m_angle > 0.0f)
    {
        vertex2.m_color = ColorInteger(low);
        vertex0.m_color = ColorInteger(high);
        vertex1.m_color = ColorInteger(high);
        vertex3.m_color = ColorInteger(high);
    }
    else
    {
        vertex3.m_color = ColorInteger(high);
        vertex0.m_color = ColorInteger(low);
        vertex1.m_color = ColorInteger(low);
        vertex2.m_color = ColorInteger(low);
    }
    AddQuad(indices, first, second, isLeft);
}

#pragma inline_depth(8)

void Frise::Unk27FE98(FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (!FindLines(edges, runs, lines))
        return;
    MakeSideLines(edges, runs, lines);
    CloseLines();
}

void Frise::MakeSideLines(const FriseEdges& edges, const FriseEdgeRuns& runs, const FriseCollisionRuns& lines)
{
    const FriseConfig* config = GetConfig();
    if (!config)
        return;
    FrisePoints points;
    points.Reserve((m_builder->m_edgeCount + 1) * 3);
    const FriseEdgeRun* previous = NULL;
    f32 previousHeight = -1.0f;
    u32 runCount = runs.size();
    u32 count = lines.size();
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
                AddPointsBetween(config, points, edges, firstRun, line, 1, height, line.m_previousHeight);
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
            {
                u32 size = points.GetSize();
                AddPointsBetween(config, points, edges, run, line, -1, height, previousHeight);
                const Path* next = GetCollisionMaterial(config, run.m_texture);
                if (next)
                {
                    range.m_end = size + Max<s32>(0, points.GetSize() - size - 2);
                    ranges.push_back(range);
                    range.m_first = range.m_end;
                    range.m_material = *next;
                }
            }
            u32 rest = 0;
            if (j == line.m_runCount - 1)
                rest = line.m_rest;
            if (config->m_unk174)
                Unk297A64(config, points, edges, run, offset, rest, 1, height, config->m_unk178);
            else
                Unk297C28(config, points, edges, run, offset, rest, 1, height);
            previousHeight = height;
            previous = &run;
            offset = 0;
        }
        const FriseEdgeRun& nextRun = runs[(line.m_run + line.m_runCount) % runCount];
        if (nextRun.m_texture != -1 && -1.0f != line.m_nextHeight)
        {
            bbool isDone = 0;
            const FriseEdge& edge = edges[nextRun.m_first];
            if (IsHole(edge) && Unk27BF78(edge) && previous)
            {
                isDone = 1;
                Unk299B5C(config, points, edges[(m_builder->m_edgeCount + previous->m_first + previous->m_count - 1) % m_builder->m_edgeCount], edge.m_point, height);
            }
            if (!isDone)
                AddPointsBetween(config, points, edges, nextRun, line, 0, line.m_nextHeight, height);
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

bbool Frise::Unk280670(const FriseEdges& edges, u32 index, u32 previous, u32 before) const
{
    if (m_mode == Mode_Unk5)
        return 1;
    u32 side = GetSide(edges[previous].m_direction);
    if (side == GetSide(edges[before].m_direction))
        return 0;
    return side != GetSide(edges[index].m_direction);
}

}  // namespace engine