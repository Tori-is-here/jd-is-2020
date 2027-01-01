#include "Frise.h"

namespace engine {

f32 Frise::GetEndLength(f32 scale) const { return m_builder->m_unk1C.m_y * scale; }

// Makes room for the pictures at both ends
void Frise::ShortenEnds(FriseEdges& edges, f32 start, f32 end)
{
    if (!m_builder->m_edgeCount)
        return;
    FriseEdge& first = edges[0];
    f32 length = SquareRoot(GetSquaredLength(first.m_vector));
    f32 cut = start * first.m_scale;
    Vec2 position;
    if (m_builder->m_edgeCount == 1 && cut > 0.5f * length + 0.001f)
        position = first.m_position + first.m_direction * (0.5f * length - 0.001f);
    else if (length > 0.001f + cut)
        position = first.m_position + first.m_direction * cut;
    else
        position = first.m_position + (length - 0.001f) * first.m_direction;
    SetEdgeStart(first, position);

    FriseEdge& last = edges[m_builder->m_edgeCount - 1];
    f32 lastLength = Sqrt(GetSquaredLength(last.m_vector));
    f32 lastCut = m_builder->m_unk30 * (end * last.m_endSize);
#define cut lastCut
#define length lastLength
    FloatPair vector;
    if (length > 0.001f + cut)
        vector = (last.m_vector - last.m_direction * cut).Load();
    else
        vector = (last.m_direction * 0.001f).Load();
    SetEdgeVector(last, vector);
#undef cut
#undef length
}

// A frieze with its own picture at each end. Both are a quarter as wide as the
// texture
void Frise::Unk2838A4(FriseEdges& edges, FriseEdgeRuns& runs, f32 unk)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    MakeEdges(edges);
    m_builder->m_unk8 = unk;
    f32 length = GetEndLength(0.25f);
    ShortenEnds(edges, length, length);
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!MakeRun(edges, runs))
        return;
    Unk29B434(config, edges, runs[0]);
    Vec2 start, end;
    GetQuarters(start, end);
    AddWithEnds(0.25f, edges, runs, start, end);
}

// All edges have the same texture. Returns whether there is one
bbool Frise::MakeRun(const FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return 0;
    runs.Reserve(1);
    FriseEdgeRun run;
    run.m_count = m_builder->m_edgeCount;
    run.m_texture = FindTexture(config);
    runs.push_back(run);
    if (run.m_texture == -1)
        return 0;
    return 1;
}

// start and end are where the pictures of the ends are in the texture, from
// left to right. They are as wide as scale
void Frise::AddWithEnds(f32 scale, const FriseEdges& edges, const FriseEdgeRuns& runs, const Vec2& start, const Vec2& end)
{
    FriseConfig* config = GetConfig();
    u32 startLow, startHigh, endHigh, endLow;
    u16 firstHigh = 0;
    u16 firstLow = 0;
    u32 i = 0;
    const FriseEdgeRun& run = runs[i];
    Unk28FB64(config->m_textures[run.m_texture], startHigh, startLow, endHigh, endLow, 0);
    f32 low = 0.5f, high = 0.0f, endsLow = 1.0f, endsHigh = 0.5f;
    if (m_builder->m_unk34_1)
    {
        high = 0.5f;
        low = 0.0f;
        endsHigh = 1.0f;
        endsLow = 0.5f;
    }
    Vec2 lowPosition;
    Vec2 highPosition;
    lowPosition.m_x = Unk29B348();
    lowPosition.m_y = low;
    highPosition.m_x = lowPosition.m_x;
    highPosition.m_y = high;
    Vec2 positions[4];
    Vec2 texturePositions[4];
    f32 depths[4];
    u32 colors[4];

    bbool isOnly = 0;
    f32 length = GetEndLength(scale);
    f32 width = scale * m_builder->m_unkC;
    const FriseEdge& first = edges[0];
    f32 height = first.m_startSize;
    if (m_builder->m_edgeCount == 1 && first.m_isCut)
    {
        isOnly = 1;
        height = 0.5f * (height + first.m_endSize);
    }
    if (!Unk27BF78(first))
    {
        GetStartQuad(config, first, positions, height, isOnly, m_builder->m_unk30 * (length * first.m_startSize), depths);
        GetStartColors(colors, startLow, startHigh, endLow, endHigh);
    }
    if (config->m_areEndsInLine)
    {
        texturePositions[0] = Vec2(lowPosition.m_x - width, endsLow);
        texturePositions[1] = Vec2(texturePositions[0].m_x, endsHigh);
        texturePositions[2] = Vec2(lowPosition.m_x, endsLow);
        texturePositions[3] = Vec2(highPosition.m_x, endsHigh);
    }
    else
    {
        texturePositions[0] = Vec2(start.m_x, endsLow);
        texturePositions[1] = Vec2(start.m_x, endsHigh);
        texturePositions[2] = Vec2(start.m_y, endsLow);
        texturePositions[3] = Vec2(start.m_y, endsHigh);
    }
    if (m_builder->m_unk34_5)
    {
        Vector<u16>& indices = m_geometry.m_movingIndices[run.m_texture].m_indices;
        if (!Unk27BF78(first))
            AddMovingQuad(config->m_wave, indices, positions, texturePositions, colors, 1, 1, isOnly, depths);
        Unk292E14(config, edges, run, indices, startHigh, startLow, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC);
        if (!Unk27BF78(first) && !isOnly && m_geometry.m_movingVertices.size() > 5)
            CopyWave(m_geometry.m_movingVertices[3], m_geometry.m_movingVertices[5]);
    }
    else
    {
        Vector<u16>& indices = m_geometry.m_stillIndices[run.m_texture].m_indices;
        if (!Unk27BF78(first))
            AddStillQuad(indices, positions, texturePositions, colors, 1, depths);
        Unk296C28(config, edges, run, indices, startHigh, startLow, startHigh, startLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC);
    }

    const FriseEdge& last = edges[m_builder->m_edgeCount - 1];
    if (Unk27BF78(last))
        return;
    if (!isOnly)
        height = last.m_endSize;
    GetEndQuad(config, last, positions, height, isOnly, m_builder->m_unk30 * (length * last.m_endSize), depths);
    GetEndColors(colors, startLow, startHigh, endLow, endHigh);
    if (config->m_areEndsInLine)
    {
        texturePositions[0].m_x = lowPosition.m_x;
        texturePositions[1].m_x = lowPosition.m_x;
        texturePositions[2].m_x = width + lowPosition.m_x;
        texturePositions[3].m_x = texturePositions[2].m_x;
    }
    else
    {
        texturePositions[0].m_x = end.m_x;
        texturePositions[1].m_x = end.m_x;
        texturePositions[2].m_x = end.m_y;
        texturePositions[3].m_x = end.m_y;
    }
    if (m_builder->m_unk34_5)
    {
        AddMovingQuad(config->m_wave, m_geometry.m_movingIndices[run.m_texture].m_indices, positions, texturePositions, colors, 0, 0, 1, depths);
        u32 count = m_geometry.m_movingVertices.size();
        if (count > 6)
        {
            u32 index = count - 5;
            if (last.m_isCut && last.m_angle < 0.0f)
                index = FindMovingVertex(index);
            if (index != u32(-1))
                CopyWave(m_geometry.m_movingVertices[count - 3], m_geometry.m_movingVertices[index]);
        }
    }
    else
        AddStillQuad(m_geometry.m_stillIndices[run.m_texture].m_indices, positions, texturePositions, colors, 0, depths);
}

void Frise::Unk284100(FriseEdges& edges, FriseEdgeRuns& runs, FriseCollisionRuns& lines)
{
    if (!FindLines(edges, runs, lines))
        return;
    MakeLines(edges, runs, lines);
    CloseLines();
}

void Frise::GetQuarters(Vec2& start, Vec2& end) const
{
    if (m_builder->m_unkC < 0.0f)
    {
        start.m_x = 0.25f;
        start.m_y = 0.0f;
        end.m_x = 0.5f;
        end.m_y = 0.25f;
    }
    else
    {
        start.m_x = 0.25f;
        start.m_y = 0.5f;
        end.m_x = 0.0f;
        end.m_y = 0.25f;
    }
    if (m_unk144)
    {
        start.m_x += 0.5f;
        start.m_y += 0.5f;
    }
    if (m_unk148)
    {
        end.m_x += 0.5f;
        end.m_y += 0.5f;
    }
}

}  // namespace engine
