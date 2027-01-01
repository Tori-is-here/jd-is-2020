#include "Frise.h"

#include <math.h>

namespace engine {

// The same kind as in FriseSides.cpp, but each picture is as wide as the whole
// texture, and both directions of a bend share one

// The directions that belong to a side
static FriseSideRange s_sideRanges[5] = {
    FriseSideRange(-0.7853982f, 0.7853982f, 0),
    FriseSideRange(-2.3561945f, -0.7853982f, 1),
    FriseSideRange(0.7853982f, 2.3561945f, 2),
    FriseSideRange(2.3561945f, 3.1415927f, 3),
    FriseSideRange(-3.1415927f, -2.3561945f, 3),
};

static FriseWideSideTexture s_sideTextures[FriseSide_Count] = {
    FriseWideSideTexture(0.125f, 0.0f,
        Vec2(0.0f, 0.625f), Vec2(0.0f, 0.5f), Vec2(1.0f, 0.625f), Vec2(1.0f, 0.5f), Vec2::c_zero),
    FriseWideSideTexture(0.25f, 0.125f,
        Vec2(0.0f, 0.625f), Vec2(1.0f, 0.625f), Vec2(0.0f, 0.75f), Vec2(1.0f, 0.75f), Vec2::c_zero),
    FriseWideSideTexture(0.5f, 0.375f,
        Vec2(1.0f, 1.0f), Vec2(0.0f, 1.0f), Vec2(1.0f, 0.875f), Vec2(0.0f, 0.875f), Vec2::c_zero),
    FriseWideSideTexture(0.375f, 0.25f,
        Vec2(1.0f, 0.75f), Vec2(1.0f, 0.875f), Vec2(0.0f, 0.75f), Vec2(0.0f, 0.875f), Vec2::c_zero),
};

// The first texture of the line that is being made
static s32 s_texture;

static inline u32 GetWideSide(const Vec2& direction)
{
    f32 angle = atan2f(direction.m_y, direction.m_x);
    for (u32 i = 0; i < 5; ++i)
    {
        if (angle >= s_sideRanges[i].m_from && angle <= s_sideRanges[i].m_to)
            return s_sideRanges[i].m_side;
    }
    return 0;
}

void Frise::Unk28783C(FriseEdges& edges, FriseEdgeRuns& runs)
{
    MakeEdges(edges);
    m_builder->m_unk8 = 1.0f;
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!MakeWideSideRuns(edges, runs))
        return;
    Unk29B6CC(edges, runs);
    AddWideSides(edges, runs);
}

// The first edge of a loop that is at another side than the one before
inline u32 Frise::FindFirstWideSide(const FriseEdges& edges) const
{
    if (!m_points.IsLoop())
        return 0;
    u32 side = GetWideSide(edges[0].m_direction);
    for (u32 i = 1; i < m_builder->m_edgeCount; ++i)
    {
        if (side != GetWideSide(edges[i].m_direction))
            return i;
    }
    return 0;
}

bbool Frise::MakeWideSideRuns(const FriseEdges& edges, FriseEdgeRuns& runs)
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

    GetShortBendLength(config);
    u32 side, count, index;
    index = FindFirstWideSide(edges);
    side = GetWideSide(edges[index].m_direction);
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
        if (!Unk27BF78(edges[run.m_first]))
        {
            while (count < m_builder->m_edgeCount)
            {
                index %= m_builder->m_edgeCount;
                const FriseEdge& edge = edges[index];
                if (Unk27BF78(edge))
                    break;
                side = GetWideSide(edge.m_direction);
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
            side = GetWideSide(edges[index].m_direction);
        }
        runs.push_back(run);
    }
    return 1;
}

// Makes the triangles of all runs, and those of the bends between them
void Frise::AddWideSides(const FriseEdges& edges, const FriseEdgeRuns& runs)
{
    u32 runLow, runHigh;
    const FriseConfig* config = GetConfig();
    u32 count = runs.size();
    u16 firstHigh = 0, firstLow = 0;
    u32 low, high;
    GetColors(config->m_textures[s_texture], high, low);
    Vector<u16>& indices = m_geometry.m_stillIndices[s_texture].m_indices;
    for (u32 i = 0; i < count; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        const FriseEdge& edge = edges[run.m_first];
        runLow = low;
        runHigh = high;
        if (0.0f != edge.m_angle && !Unk27BF78(edge))
        {
            const FriseEdge& previous = edges[(run.m_first + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
            if (!Unk27BF78(previous))
                AddBend(config, indices, edge, previous, s_sideTextures[run.m_side].m_bend, runHigh, runLow, -1.0f, 1);
        }
        f32 end = s_sideTextures[run.m_side].m_end;
        Vec2 highPosition(Unk29B348(), end);
        Vec2 lowPosition(highPosition.m_x, s_sideTextures[run.m_side].m_start);
        Unk296C28(config, edges, run, indices, runHigh, runLow, runHigh, runLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC);
    }
}

}  // namespace engine
