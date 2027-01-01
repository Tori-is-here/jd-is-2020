#include "Frise.h"

namespace engine {

// How much of the texture the parts of a frieze need

// Of the outer side of the bend before an edge
f32 Frise::GetCornerLength(FriseConfig* config, const FriseEdgeRun& run, const FriseEdge& edge, const FriseEdge& previous) const
{
    f32 length = 0.0f;
    if (config->m_areBendsSmooth)
    {
        length = GetRoundLength(config, AbsSingle(edge.m_angle), run.m_unk10, edge.m_startSize, edge.m_scale);
        if (!HasSameSize(previous, edge))
        {
            length += GetRoundLength(config, AbsSingle(edge.m_angle), run.m_unk10, previous.m_endSize, edge.m_scale);
            length *= 0.5f;
        }
    }
    else if (edge.m_angle > 0.0f)
    {
        length = GetTextureLength(SubtractPairs(edge.m_startHigh, edge.m_high), edge.m_angle, run.m_unk10, 1.0f);
        if (!HasSameSize(previous, edge))
        {
            length += GetTextureLength(SubtractPairs(previous.m_endHigh, edge.m_high), edge.m_angle, run.m_unk10, 1.0f);
            length *= 0.5f;
        }
    }
    else
    {
        length = GetTextureLength(SubtractPairs(edge.m_startLow, edge.m_low), edge.m_angle, run.m_unk10, 1.0f);
        if (!HasSameSize(previous, edge))
        {
            length += GetTextureLength(SubtractPairs(previous.m_endLow, edge.m_low), edge.m_angle, run.m_unk10, 1.0f);
            length *= 0.5f;
        }
    }
    return length;
}

void Frise::UpdateTextureLength(FriseEdge& edge, const FriseEdge* previous, const FriseEdge* next, f32 scale) const
{
    f32 size = edge.m_startSize + edge.m_endSize;
    if (size < 0.00001f)
    {
        edge.m_unk44 = 0.0f;
        return;
    }
    if (previous && Unk27BF78(*previous) && next && Unk27BF78(*next))
        edge.m_unk44 = m_points.GetPoints()[edge.m_point].m_length;
    else if (previous && Unk27BF78(*previous))
        edge.m_unk44 = edge.m_length + Sqrt(GetSquaredLength(edge.m_position + edge.m_vector * edge.m_from - m_points.GetPoints()[edge.m_point].m_position));
    else if (next && Unk27BF78(*next))
        edge.m_unk44 = edge.m_length + Sqrt(GetSquaredLength(edge.m_position + edge.m_vector * edge.m_to - m_points.GetPoints()[next->m_point].m_position));
    else
        edge.m_unk44 = edge.m_length;
    edge.m_unk44 /= size * scale;
}

// For each edge of a run, with the bends
void Frise::Unk29ADDC(FriseConfig* config, FriseEdges& edges, FriseEdgeRun& run)
{
    f32 scale = 0.5f / m_builder->m_unk1C.m_x;
    FriseEdge* edge = &edges[run.m_first];
    const FriseEdge* previous = NULL;
    const FriseEdge* next = NULL;
    f32 rest = 0.0f;
    f32 lastDirection = 0.0f;
    if (m_points.IsLoop() || run.m_first + 1 < m_builder->m_edgeCount)
        next = &edges[GetNext(run.m_first)];
    if (m_points.IsLoop() || run.m_first)
        previous = &edges[GetPrevious(run.m_first)];
    UpdateTextureLength(*edge, previous, next, scale);
    u32 i = 1;
    if (run.m_count > 1)
    for (; i < run.m_count; ++i)
    {
        u32 index = (run.m_first + i) % m_builder->m_edgeCount;
        FriseEdge* current = &edges[index];
        const FriseEdge* following = NULL;
        if (m_points.IsLoop() || index + 1 < m_builder->m_edgeCount)
            following = &edges[GetNext(index)];
        UpdateTextureLength(*current, edge, following, scale);
        f32 length = GetCornerLength(config, run, *current, *edge);
        f32 direction = Select(current->m_angle, 1.0f, -1.0f);
        if (edge->m_isCut)
        {
            if (i == 1)
                rest += length;
        }
        else
        {
            if (current->m_isCut && i == run.m_count - 1)
                edge->m_unk44 += length;
            if (direction == lastDirection)
                edge->m_unk44 += length + rest;
            else
                edge->m_unk44 += Max(rest, length);
            rest = 0.0f;
        }
        lastDirection = direction;
        edge = current;
        rest += length;
    }
    if (!edge->m_isCut)
        edge->m_unk44 += rest;
}

// The number of triangles in a round corner
u32 Frise::GetCornerCount(f32 angle, f32 smoothness, f32 scale) const
{
    return Max(u32(1), u32(f32(floor(scale * (angle * smoothness) + 0.5f))));
}

f32 Frise::GetRoundLength(FriseConfig* config, f32 angle, f32 scale, f32 size, f32 cornerScale) const
{
    u32 count = GetCornerCount(angle, config->m_cornerSmoothness, cornerScale);
    f32 length = GetChord(angle / f32(count), size) * scale;
    return 0.5f * (length * f32(count));
}

void Frise::GetBendSteps(FriseConfig* config, const FriseEdge& next, u32& count, f32& angle, f32& step, f32& half, f32 scale, f32 direction) const
{
    f32 whole = AbsSingle(next.m_angle);
    count = GetCornerCount(whole, config->m_cornerSmoothness, next.m_scale);
    angle = whole / f32(count);
    step = direction * (GetChord(angle, next.m_startSize) * scale);
    half = 0.5f * (step * f32(count));
}

f32 Frise::GetTextureLength(const Vec2& x, f32 angle, f32 scale, f32 direction) const
{
    return direction * (SquareRoot(GetSquaredLength(x)) * scale);
}

// Where the texture starts in the next part of the line
f32 Frise::Unk29B348()
{
    if (0.0f == m_unk10C || 0.0f == m_builder->m_unk8)
        return 0.0f;
    m_unk10C = Modulo(m_unk10C, 1.0f / m_builder->m_unk8);
    m_unk10C = floor(m_unk10C);
    return m_unk10C * m_builder->m_unk8;
}

// Stretches the texture, so that it ends with the run
void Frise::Unk29B434(FriseConfig* config, FriseEdges& edges, FriseEdgeRun& run)
{
    Unk29ADDC(config, edges, run);
    if (0.0f == m_builder->m_unk8)
    {
        run.m_unk10 = 0.0f;
        return;
    }
    f32 length = 0.0f;
    for (u32 i = 0; i < run.m_count; ++i)
        { u32 index = (run.m_first + i) % m_builder->m_edgeCount; length += edges[index].m_unk44; }
    if (0.0f == length)
    {
        run.m_unk10 = 0.0f;
        return;
    }
    f32 scale = 1.0f / m_builder->m_unk1C.m_y;
    length *= scale;
    f32 whole = floor(length);
    f32 count = floor(0.5f + (length - whole) / m_builder->m_unk8);
    f32 textureLength = Max(m_builder->m_unk8, m_builder->m_unk8 * count + whole);
    run.m_unk10 = scale * textureLength / length;
}

bbool Frise::Unk29B6CC(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    bbool result = 0;
    u32 count = runs.size();
    for (u32 i = 0; i < count; ++i)
    {
        FriseEdgeRun& run = runs[i];
        if (run.m_texture != -1)
        {
            result = 1;
            Unk29B434(config, edges, run);
        }
    }
    return result;
}

// Without stretching it
void Frise::Unk29B754(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    f32 scale = m_builder->m_unk8 / m_builder->m_unk1C.m_y;
    u32 count = runs.size();
    for (u32 i = 0; i < count; ++i)
    {
        FriseEdgeRun& run = runs[i];
        if (run.m_texture >= 0)
        {
            Unk29ADDC(config, edges, run);
            run.m_unk10 = scale;
        }
    }
}

// Joins those with the same texture
void Frise::Unk29B804(FriseEdgeRuns& runs)
{
    u32 count = runs.size();
    if (count < 2)
        return;
    u32 index = 0;
    if (m_points.IsLoop())
    {
        u32 last = count - 1;
        while (runs[last].m_texture == runs[index].m_texture && last)
        {
            index = last;
            --last;
        }
    }
    FriseEdgeRuns joined;
    joined.Reserve(count);
    joined.push_back(runs[index]);
    u32 last = 0;
    for (u32 i = 1; i < count; ++i)
    {
        index = (index + 1) % count;
        const FriseEdgeRun& run = runs[index];
        FriseEdgeRun& lastRun = joined[last];
        if (lastRun.m_texture == run.m_texture)
            lastRun.m_count += run.m_count;
        else
        {
            joined.push_back(run);
            ++last;
        }
    }
    runs = joined;
}

bbool Frise::IsNegative(f32 x) const { return x < 0.0f; }

void Frise::MoveTexture(const FriseEdgeRun& run, const FriseEdge& edge, Vec2& high, Vec2& low, f32 direction, f32 highRest, f32 lowRest) const
{
    f32 length = direction * (edge.m_unk44 * run.m_unk10);
    high.m_x += length + highRest;
    low.m_x += length + lowRest;
}

// Moves the texture back by the halves of a bend
void Frise::CenterBend(FriseBend& bend, Vec2& texturePosition, f32 first, f32 second) const
{
    if (!bend.m_edge->m_isCut)
    {
        if (bend.m_next->m_isCut && *bend.m_index == bend.m_run->m_count - 1)
            bend.m_texture->m_x -= first + second;
        else
            bend.m_texture->m_x -= first;
        texturePosition.m_x = bend.m_texture->m_x;
        *bend.m_rest -= second;
    }
    else
        *bend.m_rest -= first + second;
}

// Bends between sides of different sizes need more triangles
f32 Frise::GetBendScale(const FriseEdge& next, const FriseEdge& edge) const
{
    f32 difference = AbsSingle(next.m_startSize - edge.m_endSize);
    return Max(next.m_scale, m_builder->m_unk30 * difference);
}

}  // namespace engine
