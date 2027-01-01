#include "Frise.h"

namespace engine {

// A frieze with one picture that goes along the whole line
void Frise::Unk28846C(FriseEdges& edges, FriseEdgeRuns& runs)
{
    MakeEdges(edges);
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!Unk28853C(edges, runs))
    {
        MakeFillBorder(edges);
        return;
    }
    const FriseConfig* config = GetConfig();
    if (m_points.IsLoop())
        Unk29B434(config, edges, runs[0]);
    else
        Unk29B754(edges, runs);
    AddSingle(edges, runs);
}

// All edges have the same texture. Returns whether there is one
bbool Frise::Unk28853C(const FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    runs.Reserve(1);
    FriseEdgeRun run;
    run.m_count = m_builder->m_edgeCount;
    run.m_texture = FindTexture(config);
    runs.push_back(run);
    if (run.m_texture == -1)
        return 0;
    return 1;
}

void Frise::AddSingle(const FriseEdges& edges, const FriseEdgeRuns& runs)
{
    const FriseConfig* config = GetConfig();
    if (!config)
        return;
    u16 firstHigh = 0, firstLow = 0;
    const FriseEdgeRun& run = runs[0];
    u32 startLow, startHigh, endHigh, endLow;
    Unk28FB64(config->m_textures[run.m_texture], startHigh, startLow, endHigh, endLow, 0);
    f32 high = m_unk110;
    f32 low = m_unk110 + m_unk118;
    if (m_builder->m_unk34_1)
    {
        f32 old = high;
        high = low;
        low = old;
    }
    Vec2 highPosition(m_unk10C, high);
    Vec2 lowPosition(m_unk10C, low);
    if (m_builder->m_unk34_5)
        Unk292E14(config, edges, run, m_geometry.m_movingIndices[run.m_texture].m_indices, startHigh, startLow, endHigh, endLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC);
    else
        Unk296C28(config, edges, run, m_geometry.m_stillIndices[run.m_texture].m_indices, startHigh, startLow, endHigh, endLow, firstHigh, firstLow, highPosition, lowPosition, m_builder->m_unkC);
}

}  // namespace engine
