#include "Frise.h"

#include <math.h>

namespace engine {

// This kind has a texture for each direction of the line, and more triangles
// for the corners between two of them

// The part of a turn that has a texture of its own
static f32 s_directionStep = 0.3926991f;

// Edges with more than this angle between them aren't joined
static f32 s_maxAngle = 0.5235988f;

// How far the corner is from the middle of its circle in the texture
static const f32 s_offset = 0.25f * cosf(0.7853982f);

// The corner of a line that starts, for each eighth of a turn
static FriseCornerTexture s_cornerTextures[9] = {
    FriseCornerTexture(Vec2(0.75f, 0.75f), Vec2(0.75f - s_offset, 0.75f + s_offset), Vec2(0.75f, 0.5f)),
    FriseCornerTexture(Vec2(0.75f, 0.75f), Vec2(0.75f - s_offset, 0.75f + s_offset), Vec2(0.75f, 0.5f)),
    FriseCornerTexture(Vec2(0.25f, 0.5f), Vec2(0.0f, 0.5f), Vec2(0.25f, 0.25f)),
    FriseCornerTexture(Vec2(0.25f, 0.75f), Vec2(0.25f - s_offset, 0.75f - s_offset), Vec2(0.25f, 0.5f)),
    FriseCornerTexture(Vec2::c_zero, Vec2::c_zero, Vec2::c_zero),
    FriseCornerTexture(Vec2(0.75f, 0.75f), Vec2(0.75f, 1.0f), Vec2(0.75f - s_offset, 0.75f + s_offset)),
    FriseCornerTexture(Vec2(0.5f, 0.25f), Vec2(0.5f, 0.5f), Vec2(0.25f, 0.25f)),
    FriseCornerTexture(Vec2(0.25f, 0.75f), Vec2(0.25f, 1.0f), Vec2(0.25f - s_offset, 0.75f - s_offset)),
    FriseCornerTexture(Vec2(0.25f, 0.75f), Vec2(0.25f, 1.0f), Vec2(0.25f - s_offset, 0.75f - s_offset)),
};

// The same of the line before it
static FriseCornerTexture s_previousCornerTextures[9] = {
    FriseCornerTexture(Vec2(0.25f, 0.75f), Vec2(0.25f, 0.5f), Vec2(0.25f + s_offset, 0.75f + s_offset)),
    FriseCornerTexture(Vec2(0.25f, 0.75f), Vec2(0.25f, 0.5f), Vec2(0.25f + s_offset, 0.75f + s_offset)),
    FriseCornerTexture(Vec2(0.75f, 0.5f), Vec2(0.75f, 0.25f), Vec2(1.0f, 0.5f)),
    FriseCornerTexture(Vec2(0.75f, 0.75f), Vec2(0.75f, 0.5f), Vec2(0.75f + s_offset, 0.75f - s_offset)),
    FriseCornerTexture(Vec2::c_zero, Vec2::c_zero, Vec2::c_zero),
    FriseCornerTexture(Vec2(0.25f, 0.75f), Vec2(0.25f + s_offset, 0.75f + s_offset), Vec2(0.25f, 1.0f)),
    FriseCornerTexture(Vec2(0.5f, 0.25f), Vec2(0.75f, 0.25f), Vec2(0.5f, 0.5f)),
    FriseCornerTexture(Vec2(0.75f, 0.75f), Vec2(0.75f + s_offset, 0.75f - s_offset), Vec2(0.75f, 1.0f)),
    FriseCornerTexture(Vec2(0.75f, 0.75f), Vec2(0.75f + s_offset, 0.75f - s_offset), Vec2(0.75f, 1.0f)),
};

// The angle that a corner has in the texture
static f32 s_cornerAngles[9] = {2.3561945f, 2.3561945f, 1.5707964f, 0.7853982f, 0.0f, 0.7853982f, 1.5707964f, 2.3561945f, 2.3561945f};

inline u32 GetDirectionIndex(Vec2 direction)
{
    f32 angle = atan2f(direction.m_y, direction.m_x);
    return u32(f32(floor(0.5f + (3.1415927f + angle) / s_directionStep)));
}

inline s32 GetDirectionTexture(FriseConfig* config, const Vec2& direction)
{
    return config->m_directionTextures[GetDirectionIndex(direction)];
}

inline bbool IsSharp(const FriseEdge& edge)
{
    bbool result = edge.m_angle <= -s_maxAngle || edge.m_angle >= s_maxAngle;
    return result;
}

// The first edge of a loop that can't be joined to the one before
u32 Frise::FindFirstDirection(const FriseEdges& edges, FriseConfig* config) const
{
    if (!m_points.IsLoop())
        return 0;
    if (edges[0].m_angle >= s_maxAngle || edges[0].m_angle <= -s_maxAngle)
        return 0;
    s32 texture = GetDirectionTexture(config, edges[0].m_direction);
    for (u32 i = 1; i < m_builder->m_edgeCount; ++i)
    {
        const FriseEdge& edge = edges[i];
        if (edge.m_angle >= s_maxAngle || edge.m_angle <= -s_maxAngle)
            return i;
        if (texture != GetDirectionTexture(config, edge.m_direction))
            return i;
    }
    return 0;
}

void Frise::Unk28E770(FriseEdges& edges, FriseEdgeRuns& runs)
{
    MakeEdges(edges);
    m_builder->m_unk8 = 0.25f;
    m_builder->m_unk2C = 0.0f;
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!MakeDirectionRuns(edges, runs))
        return;
    if (!Unk29B6CC(edges, runs))
        return;
    AddDirections(edges, runs);
}

bbool Frise::MakeDirectionRuns(const FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return 0;
    runs.Reserve(m_builder->m_edgeCount);
    FriseEdgeRun run;
    run.m_count = m_builder->m_edgeCount;
    if (FindTexture(config) == -1)
    {
        runs.push_back(run);
        return 0;
    }

    s32 texture;
    u32 count, index;
    index = FindFirstDirection(edges, config);
    texture = GetDirectionTexture(config, edges[index].m_direction);
    for (count = 0; count < m_builder->m_edgeCount;)
    {
        run.m_first = index;
        run.m_texture = texture;
        run.m_count = 1;
        ++count;
        ++index;
        while (count < m_builder->m_edgeCount)
        {
            index %= m_builder->m_edgeCount;
            texture = GetDirectionTexture(config, edges[index].m_direction);
            if (run.m_texture != texture || IsSharp(edges[index]))
                break;
            ++run.m_count;
            ++count;
            ++index;
        }
        runs.push_back(run);
    }
    return 1;
}

void Frise::AddDirections(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    u16 firstHigh = 0, firstLow = 0;
    u32 count = runs.size();
    for (u32 i = 0; i < count; ++i)
    {
        const FriseEdgeRun& run = runs[i];
        if (run.m_texture == -1)
            continue;
        FriseConfig::Texture& texture = config->m_textures[run.m_texture];
        FriseIndices& list = m_geometry.m_stillIndices[run.m_texture];
        u32 low, high;
        GetColors(texture, high, low);
        FriseEdge& edge = edges[run.m_first];
        if (0.0f != edge.m_angle)
        {
            const FriseEdgeRun& previousRun = runs[(i + count - 1) % count];
            const FriseEdge& previous = edges[(m_builder->m_edgeCount + previousRun.m_first + previousRun.m_count - 1) % m_builder->m_edgeCount];
            u32 previousHigh = 0, previousLow = 0;
            if (previousRun.m_texture != -1)
            {
                FriseConfig::Texture& previousTexture = config->m_textures[previousRun.m_texture];
                previousLow = previousTexture.m_color;
                previousHigh = (previousLow & 0xFFFFFF00) | previousTexture.m_unk69;
            }
            if (edge.m_angle > 0.0f)
            {
                Vec2 from = previous.m_endHigh;
                Vec2 to = edge.m_startHigh;
                if (previousRun.m_texture != -1)
                    AddCorner(config, m_geometry.m_stillIndices[previousRun.m_texture].m_indices, s_previousCornerTextures, edge.m_low, from, to, edge.m_angle, previousLow, previousHigh);
                AddCorner(config, list.m_indices, s_cornerTextures, edge.m_low, from, to, edge.m_angle, low, high);
            }
            else
            {
                Vec2 from = edge.m_startLow;
                Vec2 to = previous.m_endLow;
                if (previousRun.m_texture != -1)
                    AddCorner(config, m_geometry.m_stillIndices[previousRun.m_texture].m_indices, s_previousCornerTextures, edge.m_high, from, to, edge.m_angle, previousHigh, previousLow);
                AddCorner(config, list.m_indices, s_cornerTextures, edge.m_high, from, to, edge.m_angle, high, low);
            }
        }
        Vec2 highPosition(Unk29B348(), 0.0f);
        Vec2 lowPosition(highPosition.m_x, 0.25f);
        Unk296C28(config, edges, run, list.m_indices, high, low, high, low, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC);
    }
}

// Triangles around the corner, from one side to the other
void Frise::AddCorner(FriseConfig* config, Vector<u16>& indices, FriseCornerTexture* textures, Vec2& corner, Vec2& from, Vec2& to, f32 angle, u32 cornerColor, u32 color)
{
    Vector<SerializedVertex>& vertices = m_geometry.m_stillVertices;
    f32 limited = angle >= 0.0f ? Max(angle, 0.5235988f) : LimitAbove(angle, -0.5235988f);
    u32 index = u32(8.0f - f32(floor(0.5f + 8.0f * (3.1415927f + limited) / 6.2831855f)));
    u32 size = vertices.size();
    u16 first = size;
    u16 second = first + 1;
    f32 cornerDepth, depth;
    if (angle > 0.0f)
    {
        cornerDepth = m_builder->m_unk28;
        depth = m_builder->m_unk24;
    }
    else
    {
        cornerDepth = m_builder->m_unk24;
        depth = m_builder->m_unk28;
    }
    angle = AbsSingle(angle);
    u32 count = GetCornerCount(angle, config->m_cornerSmoothness, 1.0f);
    vertices.resize(size + count + 2);

    SerializedVertex& vertex0 = vertices[first];
    vertex0.m_position.m_x = corner.m_x;
    vertex0.m_position.m_y = corner.m_y;
    vertex0.m_position.m_z = cornerDepth;
    vertex0.m_texturePosition = Vec2(textures[index].m_corner);
    vertex0.m_color = ColorInteger(cornerColor);
    SerializedVertex& vertex1 = vertices[second];
    vertex1.m_position.m_x = from.m_x;
    vertex1.m_position.m_y = from.m_y;
    vertex1.m_position.m_z = depth;
    vertex1.m_texturePosition = Vec2(textures[index].m_from);
    vertex1.m_color = ColorInteger(color);
    indices.push_back(first);
    indices.push_back(second);
    ++second;
    if (count > 1)
    {
        f32 step = -angle / f32(count);
        f32 textureStep = s_cornerAngles[index] / f32(count);
        f32 cos, sin, textureCos, textureSin;
        Vec2 texturePosition = textures[index].m_from;
        SinCos(cos, sin, step);
        SinCos(textureCos, textureSin, textureStep);
        Vec2 position = from;
        for (u32 i = 1; i < count; ++i)
        {
            position = RotateAround(position, corner, cos, sin);
            texturePosition = RotateAround(texturePosition, textures[index].m_corner, textureCos, textureSin);
            SerializedVertex& vertex = vertices[second];
            vertex.m_position.m_x = position.m_x;
            vertex.m_position.m_y = position.m_y;
            vertex.m_position.m_z = depth;
            vertex.m_texturePosition = texturePosition;
            vertex.m_color = ColorInteger(color);
            indices.push_back(second);
            indices.push_back(first);
            indices.push_back(second);
            ++second;
        }
    }
    SerializedVertex& last = vertices[second];
    last.m_position.m_x = to.m_x;
    last.m_position.m_y = to.m_y;
    last.m_position.m_z = depth;
    last.m_texturePosition = Vec2(textures[index].m_to);
    last.m_color = ColorInteger(color);
    indices.push_back(second);
}

// If the edge before this one can't be joined to both of its neighbors
bbool Frise::Unk28F4D8(const FriseEdges& edges, FriseConfig* config, u32 index, u32 previous, u32 before) const
{
    s32 texture = GetDirectionTexture(config, edges[previous].m_direction);
    if (texture == GetDirectionTexture(config, edges[before].m_direction) && !IsSharp(edges[previous]))
        return 0;
    if (texture == GetDirectionTexture(config, edges[index].m_direction) && !IsSharp(edges[index]))
        return 0;
    return 1;
}

}  // namespace engine
