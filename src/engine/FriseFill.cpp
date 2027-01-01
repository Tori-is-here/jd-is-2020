#include "Frise.h"

#include "Triangulate.h"

namespace engine {

#pragma inline_depth(9)
static f32 s_nearDistance = 0.0001f;
static f32 s_lineDistance = 0.01f;

void Frise::Unk27D388(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config || config->m_fill.m_texture == -1)
        return;
    if (!runs.size())
        return;
    FrisePoints points;
    FindOutline(config, points, edges, runs);
    MakeFill(config, points, m_geometry.m_stillIndices[config->m_fill.m_texture].m_indices);
}

// Leaves out the points that are on a straight line
void Frise::SimplifyOutline(FriseConfig* config, FrisePoints& points, FrisePoints& result) const
{
    Vec2 last(Vec2::c_infinity), secondLast(Negate(Vec2::c_infinity.Load()));
    u32 count = 0, size = points.GetSize();
    if (size > result.GetCapacity())
        result.SetCapacity(size);
    bbool hasHeight = 1;
    if (0.0f == config->m_fill.m_height)
        hasHeight = 0;
    for (u32 i = 0; i < size; ++i)
    {
        if (GetSquaredLength(SubtractPairs(points[i], last)) < s_nearDistance)
            continue;
        if (count > 1 && hasHeight && IsOnLine(points[i], last, secondLast, s_lineDistance))
        {
            result[count - 1] = points[i];
            last = points[i];
        }
        else
        {
            result.Add(points[i]);
            ++count;
            secondLast = last;
            last = points[i];
        }
    }
}

void Frise::MakeFill(FriseConfig* config, FrisePoints& points, Vector<u16>& indices)
{
    FrisePoints outline;
    SimplifyOutline(config, points, outline);
    u32 count = outline.GetSize();
    if (count < 3)
        return;
    u32 size = count * 4;
    u16* triangles = static_cast<u16*>(operator new(size * sizeof(u16), MemoryId_Frise));
    u32 indexCount = Triangulate(&outline[0], count, triangles) * 3;
    if (indexCount > 2)
    {
        Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
        u32 first = vertices.size();
        vertices.resize(first + count);
        FillTransform transform;
        transform.Set(config->m_fill.m_angle.m_radians, config->m_fill.m_size);
        u32 color = config->m_textures[config->m_fill.m_texture].m_color;
        for (u32 i = 0; i < count; ++i)
        {
            SerializedVertex& vertex = vertices[first + i];
            const Vec2& position = outline[i];
            vertex.m_position.m_x = position.m_x;
            vertex.m_position.m_y = position.m_y;
            vertex.m_position.m_z = config->m_fill.m_depth;
            vertex.m_color = ColorInteger(color);
            transform.Apply(vertex.m_texturePosition, AddPairs(position, m_unk124), m_unk11C);
        }
        indices.Reserve(indexCount + indices.capacity());
        for (u32 i = 0; i < indexCount; ++i)
            indices.push_back(u16(first) + triangles[i]);
    }
    ::operator delete(triangles);
}

void Frise::FindOutline(FriseConfig* config, FrisePoints& points, const FriseEdges& edges, const FriseEdgeRuns& runs) const
{
    if (config->m_fill.m_isSmooth)
    {
        u32 count = u32(config->m_fill.m_smoothness) + 2;
        points.Reserve(m_builder->m_edgeCount * count);
    }
    else
        points.Reserve((m_builder->m_edgeCount + 1) * 3);

    f32 previousHeight = -1.0f;
    const FriseEdgeRun* previous = &runs[runs.size() - 1];
    if (m_points.IsLoop())
        previousHeight = GetFillHeight(config, *previous);
    else
    {
        const FriseEdge& last = edges[(previous->m_first + previous->m_count + m_builder->m_edgeCount - 1) % m_builder->m_edgeCount];
        if (Unk27BF78(last))
            points.Add(m_points.GetPoints()[last.m_point + 1].m_position);
        else
            points.Add(GetEnd(last, GetFillHeight(config, *previous)));
        const FriseEdgeRun& run = runs[0];
        const FriseEdge& first = edges[run.m_first];
        previous = NULL;
        if (Unk27BF78(first))
            points.Add(m_points.GetPoints()[first.m_point].m_position);
        else
            points.Add(GetStart(first, GetFillHeight(config, run)));
    }
    u32 runCount = runs.size();
    for (u32 i = 0; i < runCount; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        f32 height = GetFillHeight(config, run);
        if (config->m_fill.m_isSmooth)
        {
            Unk2985FC(config, points, edges, previous, run, 0, previousHeight, height, config->m_fill.m_smoothness);
            Unk297A64(config, points, edges, run, 0, 0, 0, height, config->m_fill.m_smoothness);
        }
        else
        {
            Unk298AC0(config, points, edges, previous, run, 0, height, previousHeight);
            Unk297C28(config, points, edges, run, 0, 0, 0, height);
        }
        previousHeight = height;
        previous = &run;
    }
}

f32 Frise::GetFillHeight(FriseConfig* config, const FriseEdgeRun& run) const
{
    if (m_builder->m_unk34_7)
        return 0.0f;
    f32 height;
    if (run.m_texture == -1)
        height = config->m_fill.m_height;
    else
        height = config->m_textures[run.m_texture].m_fillHeight;
    return Clamp(height, 0.0f, 1.0f);
}

// Draws the edges with the picture of the area
void Frise::MakeFillBorder(FriseEdges& edges)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    if (config->m_fill.m_texture == -1)
        return;
    m_builder->m_unk34_7 = 1;
    FillTransform transform;
    transform.Set(config->m_fill.m_angle.m_radians, config->m_fill.m_size);
    u32 colors[4];
    GetColors(config->m_textures[config->m_fill.m_texture], colors[1], colors[0]);
    colors[1] &= 0xFFFFFF00;
    colors[3] = colors[1];
    colors[2] = colors[0];
    Vector<u16>& indices = m_geometry.m_stillIndices[config->m_fill.m_texture].m_indices;
    s32 i = 0;
    for (; i < s32(m_builder->m_edgeCount - 1); ++i)
    {
        const FriseEdge& edge = edges[i];
        FriseEdge& next = edges[i + 1];
        Vec2 texturePositions[4];
        Vec2 positions[4];
        positions[0] = edge.m_low;
        transform.Apply(texturePositions[0], positions[0] + m_unk124, m_unk11C);
        positions[1] = edge.m_high;
        transform.Apply(texturePositions[1], positions[1] + m_unk124, m_unk11C);
        positions[2] = next.m_low;
        transform.Apply(texturePositions[2], positions[2] + m_unk124, m_unk11C);
        positions[3] = next.m_high;
        transform.Apply(texturePositions[3], positions[3] + m_unk124, m_unk11C);
        AddStillQuad(indices, positions, texturePositions, colors, 1, NULL);
    }
    if (m_builder->m_edgeCount)
    {
        FriseEdge& edge = edges[m_builder->m_edgeCount - 1];
        Vec2 texturePositions[4];
        Vec2 positions[4];
        positions[0] = edge.m_low;
        positions[1] = edge.m_high;
        if (m_points.IsLoop())
        {
            positions[2] = edges[0].m_low;
            positions[3] = edges[0].m_high;
        }
        else
        {
            positions[2] = edge.m_endLow;
            positions[3] = edge.m_endHigh;
        }
        transform.Apply(texturePositions[0], positions[0] + m_unk124, m_unk11C);
        transform.Apply(texturePositions[1], positions[1] + m_unk124, m_unk11C);
        transform.Apply(texturePositions[2], positions[2] + m_unk124, m_unk11C);
        transform.Apply(texturePositions[3], positions[3] + m_unk124, m_unk11C);
        AddStillQuad(indices, positions, texturePositions, colors, 1, NULL);
    }
    FriseEdge* previous = NULL;
    if (m_points.IsLoop())
        previous = &edges[m_builder->m_edgeCount - 1];
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        FriseEdge& edge = edges[i];
        edge.m_startLow = edge.m_low;
        edge.m_startHigh = edge.m_high;
        if (previous)
        {
            previous->m_endLow = edge.m_low;
            previous->m_endHigh = edge.m_high;
        }
        previous = &edge;
    }
}

}  // namespace engine
