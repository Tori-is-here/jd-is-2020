#include "Frise.h"

namespace engine {

// A frieze with its own picture at each end. Both are half as wide as the
// texture
void Frise::Unk284210(FriseEdges& edges, FriseEdgeRuns& runs)
{
    FriseConfig* config = GetConfig();
    if (!config)
        return;
    MakeEdges(edges);
    m_builder->m_unk8 = 1.0f;
    f32 length = GetEndLength(0.5f);
    ShortenEnds(edges, length, length);
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    if (!MakeRun(edges, runs))
        return;
    Unk29B434(config, edges, runs[0]);
    Vec2 start, end;
    GetHalves(start, end);
    AddWithEnds(0.5f, edges, runs, start, end);
}

void Frise::GetHalves(Vec2& start, Vec2& end) const
{
    if (m_builder->m_unkC < 0.0f)
    {
        start.m_x = 0.5f;
        start.m_y = 0.0f;
        end.m_x = 1.0f;
        end.m_y = 0.5f;
    }
    else
    {
        start.m_x = 0.5f;
        start.m_y = 1.0f;
        end.m_x = 0.0f;
        end.m_y = 0.5f;
    }
}

}  // namespace engine
