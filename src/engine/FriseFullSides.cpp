#include "Frise.h"

#include <math.h>

namespace engine {

// The same kind as in FriseSides.cpp, but there are also pictures for both ends
// of a line, and each bend has only one place in the picture

// The directions that belong to a side
static FriseSideRange s_sideRanges[5] = {
    FriseSideRange(-0.7853982f, 0.7853982f, 0),
    FriseSideRange(-2.3561945f, -0.7853982f, 1),
    FriseSideRange(0.7853982f, 2.3561945f, 2),
    FriseSideRange(2.3561945f, 3.1415927f, 3),
    FriseSideRange(-3.1415927f, -2.3561945f, 3),
};

static FriseFullSideTexture s_sideTextures[FriseSide_Count] = {
    FriseFullSideTexture(0.25f, 0.0f, 1.0f,
        Vec2(0.0f, 0.75f), Vec2(0.0f, 0.5f), Vec2(0.25f, 0.75f), Vec2(0.25f, 0.5f),
        Vec2(0.0f, 1.0f), Vec2(0.0f, 0.75f), Vec2(0.25f, 1.0f), Vec2(0.25f, 0.75f),
        Vec2(0.5f, 0.5f), Vec2(0.75f, 0.5f), Vec2(0.5f, 0.75f), Vec2(0.75f, 0.75f),
        Vec2(0.5f, 0.75f), Vec2(0.75f, 0.75f), Vec2(0.5f, 1.0f), Vec2(0.75f, 1.0f),
        Vec2(0.0f, 0.0f), Vec2(0.5f, 0.0f), Vec2(0.0f, 0.5f), Vec2(0.5f, 0.5f),
        Vec2(0.0f, 0.5f), Vec2(0.5f, 0.5f), Vec2(0.0f, 1.0f), Vec2(0.5f, 1.0f)),
    FriseFullSideTexture(0.5f, 0.25f, 1.0f,
        Vec2(0.25f, 0.5f), Vec2(0.5f, 0.5f), Vec2(0.25f, 0.75f), Vec2(0.5f, 0.75f),
        Vec2(0.0f, 0.5f), Vec2(0.25f, 0.5f), Vec2(0.0f, 0.75f), Vec2(0.25f, 0.75f),
        Vec2(0.75f, 0.5f), Vec2(1.0f, 0.5f), Vec2(0.75f, 0.75f), Vec2(1.0f, 0.75f),
        Vec2(0.75f, 0.75f), Vec2(1.0f, 0.75f), Vec2(0.75f, 1.0f), Vec2(1.0f, 1.0f),
        Vec2(0.5f, 0.0f), Vec2(1.0f, 0.0f), Vec2(0.5f, 0.5f), Vec2(1.0f, 0.5f),
        Vec2(0.5f, 0.5f), Vec2(1.0f, 0.5f), Vec2(0.5f, 1.0f), Vec2(1.0f, 1.0f)),
    FriseFullSideTexture(0.25f, 0.5f, -1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.0f, 1.0f), Vec2(0.25f, 0.75f), Vec2(0.0f, 0.75f),
        Vec2(0.5f, 1.0f), Vec2(0.25f, 1.0f), Vec2(0.5f, 0.75f), Vec2(0.25f, 0.75f),
        Vec2(1.0f, 1.0f), Vec2(0.75f, 1.0f), Vec2(1.0f, 0.75f), Vec2(0.75f, 0.75f),
        Vec2(1.0f, 0.75f), Vec2(0.75f, 0.75f), Vec2(1.0f, 0.5f), Vec2(0.75f, 0.5f),
        Vec2(1.0f, 1.0f), Vec2(0.5f, 1.0f), Vec2(1.0f, 0.5f), Vec2(0.5f, 0.5f),
        Vec2(1.0f, 0.5f), Vec2(0.5f, 0.5f), Vec2(1.0f, 0.0f), Vec2(0.5f, 0.0f)),
    FriseFullSideTexture(0.0f, 0.25f, -1.0f,
        Vec2(0.5f, 0.75f), Vec2(0.5f, 1.0f), Vec2(0.25f, 0.75f), Vec2(0.25f, 1.0f),
        Vec2(0.5f, 0.5f), Vec2(0.5f, 0.75f), Vec2(0.25f, 0.5f), Vec2(0.25f, 0.75f),
        Vec2(0.75f, 1.0f), Vec2(0.5f, 1.0f), Vec2(0.75f, 0.75f), Vec2(0.5f, 0.75f),
        Vec2(0.75f, 0.75f), Vec2(0.5f, 0.75f), Vec2(0.75f, 0.5f), Vec2(0.5f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(0.0f, 1.0f), Vec2(0.5f, 0.5f), Vec2(0.0f, 0.5f),
        Vec2(0.5f, 0.5f), Vec2(0.0f, 0.5f), Vec2(0.5f, 0.0f), Vec2(0.0f, 0.0f)),
};
static FriseFullSideTexture s_flippedSideTextures[FriseSide_Count] = {
    FriseFullSideTexture(0.25f, 0.0f, 1.0f,
        Vec2(0.5f, 0.75f), Vec2(0.5f, 0.5f), Vec2(0.25f, 0.75f), Vec2(0.25f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(0.5f, 0.75f), Vec2(0.25f, 1.0f), Vec2(0.25f, 0.75f),
        Vec2(0.5f, 1.0f), Vec2(0.75f, 1.0f), Vec2(0.5f, 0.75f), Vec2(0.75f, 0.75f),
        Vec2(0.5f, 0.75f), Vec2(0.75f, 0.75f), Vec2(0.5f, 0.5f), Vec2(0.75f, 0.5f),
        Vec2(0.0f, 1.0f), Vec2(0.5f, 1.0f), Vec2(0.0f, 0.5f), Vec2(0.5f, 0.5f),
        Vec2(0.0f, 0.5f), Vec2(0.5f, 0.5f), Vec2(0.0f, 0.0f), Vec2(0.5f, 0.0f)),
    FriseFullSideTexture(0.25f, 0.5f, -1.0f,
        Vec2(0.25f, 0.5f), Vec2(0.0f, 0.5f), Vec2(0.25f, 0.75f), Vec2(0.0f, 0.75f),
        Vec2(0.5f, 0.5f), Vec2(0.25f, 0.5f), Vec2(0.5f, 0.75f), Vec2(0.25f, 0.75f),
        Vec2(1.0f, 0.5f), Vec2(0.75f, 0.5f), Vec2(1.0f, 0.75f), Vec2(0.75f, 0.75f),
        Vec2(1.0f, 0.75f), Vec2(0.75f, 0.75f), Vec2(1.0f, 1.0f), Vec2(0.75f, 1.0f),
        Vec2(1.0f, 0.0f), Vec2(0.5f, 0.0f), Vec2(1.0f, 0.5f), Vec2(0.5f, 0.5f),
        Vec2(1.0f, 0.5f), Vec2(0.5f, 0.5f), Vec2(1.0f, 1.0f), Vec2(0.5f, 1.0f)),
    FriseFullSideTexture(0.5f, 0.25f, 1.0f,
        Vec2(0.25f, 1.0f), Vec2(0.5f, 1.0f), Vec2(0.25f, 0.75f), Vec2(0.5f, 0.75f),
        Vec2(0.0f, 1.0f), Vec2(0.25f, 1.0f), Vec2(0.0f, 0.75f), Vec2(0.25f, 0.75f),
        Vec2(0.75f, 1.0f), Vec2(1.0f, 1.0f), Vec2(0.75f, 0.75f), Vec2(1.0f, 0.75f),
        Vec2(0.75f, 0.75f), Vec2(1.0f, 0.75f), Vec2(0.75f, 0.5f), Vec2(1.0f, 0.5f),
        Vec2(0.5f, 1.0f), Vec2(1.0f, 1.0f), Vec2(0.5f, 0.5f), Vec2(1.0f, 0.5f),
        Vec2(0.5f, 0.5f), Vec2(1.0f, 0.5f), Vec2(0.5f, 0.0f), Vec2(1.0f, 0.0f)),
    FriseFullSideTexture(0.0f, 0.25f, -1.0f,
        Vec2(0.0f, 0.75f), Vec2(0.0f, 1.0f), Vec2(0.25f, 0.75f), Vec2(0.25f, 1.0f),
        Vec2(0.0f, 0.5f), Vec2(0.0f, 0.75f), Vec2(0.25f, 0.5f), Vec2(0.25f, 0.75f),
        Vec2(0.75f, 0.5f), Vec2(0.5f, 0.5f), Vec2(0.75f, 0.75f), Vec2(0.5f, 0.75f),
        Vec2(0.75f, 0.75f), Vec2(0.5f, 0.75f), Vec2(0.75f, 1.0f), Vec2(0.5f, 1.0f),
        Vec2(0.5f, 0.0f), Vec2(0.0f, 0.0f), Vec2(0.5f, 0.5f), Vec2(0.0f, 0.5f),
        Vec2(0.5f, 0.5f), Vec2(0.0f, 0.5f), Vec2(0.5f, 1.0f), Vec2(0.0f, 1.0f)),
};

// The first texture of the line that is being made
static s32 s_texture;

// The side at a corner between two other ones
static u32 s_leftCorners[FriseSide_Count] = {2, 0, 3, 1};
static u32 s_rightCorners[FriseSide_Count] = {1, 3, 0, 2};
// The side after another one
static u32 s_leftSides[FriseSide_Count] = {1, 3, 0, 2};
static u32 s_rightSides[FriseSide_Count] = {2, 0, 3, 1};

void Frise::Unk2887F8(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    MakeEdges(edges);
    m_builder->m_unk8 = 0.25f;
    if (!m_points.IsLoop())
    {
        f32 length = m_builder->m_unk1C.m_x;
        ShortenEnds(edges, length, length);
    }
    FitEdges(edges, 1);
    if (m_builder->m_edgeCount < 1)
        return;
    if (!MakeFullSideRuns(edges, runs))
        return;
    Unk29B6CC(edges, runs);
    AddFullSides(edges, runs);
}

// The same as in FriseSides.cpp
bbool Frise::Unk2888D0(FriseEdges& edges, FriseConfig* config, u32 index, u32 previousIndex)
{
    if (m_mode != Mode_Unk4)
        return 0;
    FriseEdge& edge = edges[index];
    FriseEdge& previous = edges[previousIndex];
    u32 side = GetFullSide(edge.m_direction);
    u32 previousSide = GetFullSide(previous.m_direction);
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
        || cornerSide != GetFullSide(corner.m_direction) || side != GetFullSide(edge.m_direction)
        || previousSide != GetFullSide(previous.m_direction))
    {
        edge = oldEdge;
        previous = oldPrevious;
        return 0;
    }
    InsertEdge(edges, corner, index);
    return 1;
}

u32 Frise::GetFullSide(const Vec2& direction) const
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

// If the bend at the start of an edge is so sharp that another side starts there
static inline bbool IsSharp(const FriseEdge& edge, f32 length)
{
    f32 angle = AbsSingle(edge.m_angle);
    return angle >= 1.1780972f || (angle > 1.0471976f && edge.m_length >= length);
}

// The first edge of a loop that is at another side than the one before
inline u32 Frise::FindFirstFullSide(const FriseEdges& edges, f32 length) const
{
    if (!m_points.IsLoop() || m_mode == Mode_Unk5)
        return 0;
    u32 side = GetFullSide(edges[0].m_direction);
    for (u32 i = 1; i < m_builder->m_edgeCount; ++i)
    {
        const FriseEdge& edge = edges[i];
        if (IsSharp(edge, length) && side != GetFullSide(edge.m_direction))
            return i;
    }
    return 0;
}

bbool Frise::MakeFullSideRuns(const FriseEdges& edges, FriseEdgeRuns& runs)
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

    f32 length = GetShortBendLength(config);
    u32 side, count, index;
    index = FindFirstFullSide(edges, length);
    side = GetFullSide(edges[index].m_direction);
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
            // One edge at another side doesn't end a run
            u32 otherCount = 0;
            while (count < m_builder->m_edgeCount)
            {
                index %= m_builder->m_edgeCount;
                const FriseEdge& edge = edges[index];
                if (Unk27BF78(edge))
                    break;
                side = GetFullSide(edge.m_direction);
                if (run.m_side != side)
                {
                    if (otherCount)
                        break;
                    if (IsSharp(edge, length))
                        break;
                    if (count >= m_builder->m_edgeCount - 1)
                        break;
                    if (run.m_side != GetFullSide(edges[(index + 1) % m_builder->m_edgeCount].m_direction))
                        break;
                    ++otherCount;
                }
                else
                {
                    otherCount = 0;
                }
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

// If the ends have a texture of their own
inline bbool Frise::HasOwnEnds(FriseConfig* config) const
{
    bbool result = 0;
    bbool canHaveEnds = config->m_unk290 != -1 && !m_points.IsLoop();
    if (canHaveEnds)
    {
        if (!config->m_textures[config->m_unk290].GetPath().IsDefault())
            result = 1;
    }
    return result;
}

// Makes the triangles of all runs, those of the bends between them, and the
// pictures at both ends
void Frise::AddFullSides(const FriseEdges& edges, const FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    FriseFullSideTexture* textures = m_builder->m_unk34_3 ? s_flippedSideTextures : s_sideTextures;
    bbool hasEnds = HasOwnEnds(config);
    u16 firstHigh = 0, firstLow = 0;
    u32 startLow, startHigh, endHigh, endLow;
    Unk28FB64(config->m_textures[s_texture], startHigh, startLow, endHigh, endLow, 0);

    Vec2 positions[4];
    f32 depths[4];
    u32 colors[4];
    f32 height = edges[0].m_startSize;
    bbool isOnly = 0;
    bbool hasOwnStart = 0;
    bbool hasOwnEnd = 0;
    if (m_builder->m_edgeCount == 1)
    {
        if (edges[0].m_isCut)
        {
            isOnly = 1;
            height = 0.5f * (height + edges[0].m_endSize);
        }
        if (hasEnds)
        {
            switch (m_unkBC)
            {
            case 1:
                hasOwnStart = 1;
                break;
            case 2:
                hasOwnEnd = 1;
                break;
            case 3:
                hasOwnEnd = 1;
                hasOwnStart = 1;
                break;
            }
        }
    }

    FriseIndices& list = m_geometry.m_stillIndices[s_texture];
    u32 count = runs.size();
    for (u32 i = 0; i < count; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        const FriseEdge& edge = edges[run.m_first];
        if (!Unk27BF78(edge))
        {
            if (0.0f != edge.m_angle)
            {
                const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
                if (!Unk27BF78(previous))
                {
                    if (edge.m_angle > 0.0f)
                        AddFullBend(config, list.m_indices, edge, previous, textures[run.m_side].m_left, startHigh, startLow, 1);
                    else
                        AddFullBend(config, list.m_indices, edge, previous, textures[run.m_side].m_right, startHigh, startLow, 0);
                }
            }
            else
            {
                bbool isStart = 1;
                if (run.m_first || m_points.IsLoop())
                    isStart = !Unk27BF78(edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount]);
                if (isStart)
                {
                    GetStartQuad(config, edge, positions, height, isOnly, edge.m_startSize, depths);
                    GetStartColors(colors, startLow, startHigh, endLow, endHigh);
                    if ((m_builder->m_edgeCount == 1 && hasOwnStart) || (m_builder->m_edgeCount > 1 && hasEnds && edge.m_unk84_0))
                        AddStillQuad(m_geometry.m_stillIndices[config->m_unk290].m_indices, positions, textures[run.m_side].m_ownStart, colors, 1, depths);
                    else
                        AddStillQuad(list.m_indices, positions, textures[run.m_side].m_startPositions, colors, 1, depths);
                }
            }
        }
        Vec2 highPosition(Unk29B348(), textures[run.m_side].m_end);
        Vec2 lowPosition(highPosition.m_x, textures[run.m_side].m_start);
        Unk296C28(config, edges, run, list.m_indices, startHigh, startLow, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC * textures[run.m_side].m_direction);
    }

    if (m_points.IsLoop())
        return;
    const FriseEdgeRun& run = runs[count - 1];
    const FriseEdge& edge = edges[(m_builder->m_edgeCount + run.m_first + run.m_count - 1) % m_builder->m_edgeCount];
    if (Unk27BF78(edge))
        return;
    if (!isOnly)
        height = edge.m_endSize;
    GetEndQuad(config, edge, positions, height, isOnly, edge.m_endSize, depths);
    GetEndColors(colors, startLow, startHigh, endLow, endHigh);
    if ((m_builder->m_edgeCount == 1 && hasOwnEnd) || (m_builder->m_edgeCount > 1 && hasEnds && edge.m_unk84_0))
        AddStillQuad(m_geometry.m_stillIndices[config->m_unk290].m_indices, positions, textures[run.m_side].m_ownEnd, colors, 0, depths);
    else
        AddStillQuad(list.m_indices, positions, textures[run.m_side].m_endPositions, colors, 0, depths);
}

// The quad that fills the space between two edges
void Frise::AddFullBend(FriseConfig* config, Vector<u16>& indices, const FriseEdge& edge, const FriseEdge& previous, Vec2* texturePositions, u32 high, u32 low, bbool isLeft)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    u32 size = vertices.size();
    vertices.resize(size + 4);
    u16 first = size;
    u16 second = first + 1;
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
    vertex0.m_texturePosition = Vec2(texturePositions[0]);
    SerializedVertex& vertex1 = vertices[second];
    vertex1.m_position.m_x = end->m_x;
    vertex1.m_position.m_y = end->m_y;
    vertex1.m_position.m_z = depths[1];
    vertex1.m_texturePosition = Vec2(texturePositions[1]);
    SerializedVertex& vertex2 = vertices[first + 2];
    vertex2.m_position.m_x = edge.m_startLow.m_x;
    vertex2.m_position.m_y = edge.m_startLow.m_y;
    vertex2.m_position.m_z = depths[2];
    vertex2.m_texturePosition = Vec2(texturePositions[2]);
    SerializedVertex& vertex3 = vertices[second + 2];
    vertex3.m_position.m_x = edge.m_startHigh.m_x;
    vertex3.m_position.m_y = edge.m_startHigh.m_y;
    vertex3.m_position.m_z = depths[3];
    vertex3.m_texturePosition = Vec2(texturePositions[3]);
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

void Frise::Unk28A208(FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (!FindLines(edges, runs, lines))
        return;
    MakeFullSideLines(edges, runs, lines);
    CloseLines();
}

void Frise::MakeFullSideLines(const FriseEdges& edges, const FriseEdgeRuns& runs, const FriseCollisionRuns& lines)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    FrisePoints points;
    points.Reserve((m_builder->m_edgeCount + 1) * 3);
    const FriseEdgeRun* previousRun = NULL;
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
            if (config->m_collision.m_unk24)
            {
                const FriseEdge& edge = edges[firstRun.m_first];
                const FriseEdge& previous = edges[(firstRun.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
                Vec2 between = GetPointBetween(config->m_textures[firstRun.m_texture], line, edge, previous, height, previousHeight);
                Unk298010(points, previous, edge, 1, &between, line.m_previousHeight, height, config->m_collision.m_unk28);
            }
            else
            {
                AddPointsBetween(config, points, edges, firstRun, line, 1, height, line.m_previousHeight);
            }
        }
        else
        {
            AddFirstPoints(config, edges, points, edges[line.m_edge], line.m_edge, line, height);
        }
        for (u32 j = 0; j < line.m_runCount; ++j)
        {
            const FriseEdgeRun& run = runs[(j + line.m_run) % runCount];
            height = GetCollisionHeight(config, run, line);
            if (previousRun)
            {
                if (config->m_collision.m_unk24)
                {
                    const FriseEdge& edge = edges[run.m_first];
                    const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
                    Vec2 between = GetPointBetween(config->m_textures[run.m_texture], line, edge, previous, height, previousHeight);
                    Unk298010(points, previous, edge, 0, &between, previousHeight, height, config->m_collision.m_unk28);
                }
                else
                {
                    AddPointsBetween(config, points, edges, run, line, -1, height, previousHeight);
                }
            }
            u32 rest = 0;
            if (j == line.m_runCount - 1)
                rest = line.m_rest;
            if (config->m_collision.m_unk24)
                Unk297A64(config, points, edges, run, offset, rest, 1, height, config->m_collision.m_unk28);
            else
                Unk297C28(config, points, edges, run, offset, rest, 1, height);
            previousHeight = height;
            previousRun = &run;
            offset = 0;
        }
        const FriseEdgeRun& nextRun = runs[(line.m_run + line.m_runCount) % runCount];
        if (nextRun.m_texture != -1 && -1.0f != line.m_nextHeight)
        {
            if (config->m_collision.m_unk24)
            {
                const FriseEdge& edge = edges[nextRun.m_first];
                const FriseEdge& previous = edges[(m_builder->m_edgeCount + nextRun.m_first - 1) % m_builder->m_edgeCount];
                Vec2 between = GetPointBetween(config->m_textures[nextRun.m_texture], line, edge, previous, height, previousHeight);
                Unk298010(points, previous, edge, -1, &between, height, line.m_nextHeight, config->m_collision.m_unk28);
            }
            else
            {
                AddPointsBetween(config, points, edges, nextRun, line, 0, line.m_nextHeight, height);
            }
        }
        else
        {
            AddLastPoints(config, points, edges, (line.m_edge + line.m_edgeCount + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount, line, height);
        }
        range.m_end = points.GetSize();
        ranges.push_back(range);
        FillLine(config, points, ranges, line);
        points.Clear();
        previousRun = NULL;
    }
}

bbool Frise::Unk28A96C(const FriseEdges& edges, u32 index, u32 previous, u32 before) const
{
    if (m_mode == Mode_Unk5)
        return 1;
    u32 side = GetFullSide(edges[previous].m_direction);
    if (side == GetFullSide(edges[before].m_direction))
        return 0;
    return side != GetFullSide(edges[index].m_direction);
}

}  // namespace engine
