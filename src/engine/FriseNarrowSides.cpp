#include "Frise.h"

namespace engine {

// The same kind as in FriseSides.cpp, but the picture is half as wide, so that
// each bend has only one place in it

static FriseSideTexture s_sideTextures[FriseSide_Count] = {
    FriseSideTexture(0.125f, 0.0f, 1.0f,
        Vec2(0.0f, 0.625f), Vec2(0.0f, 0.5f), Vec2(0.5f, 0.625f), Vec2(0.5f, 0.5f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(0.5f, 0.625f), Vec2(1.0f, 0.75f), Vec2(1.0f, 0.625f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.25f, 0.125f, 1.0f,
        Vec2(0.5f, 0.5f), Vec2(1.0f, 0.5f), Vec2(0.5f, 0.625f), Vec2(1.0f, 0.625f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(1.0f, 0.75f), Vec2(0.5f, 0.875f), Vec2(1.0f, 0.875f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.25f, 1.0f,
        Vec2(0.5f, 1.0f), Vec2(0.0f, 1.0f), Vec2(0.5f, 0.875f), Vec2(0.0f, 0.875f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(0.0f, 0.75f), Vec2(0.5f, 0.625f), Vec2(0.0f, 0.625f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.5f, -1.0f,
        Vec2(1.0f, 0.875f), Vec2(1.0f, 1.0f), Vec2(0.5f, 0.875f), Vec2(0.5f, 1.0f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(0.5f, 0.875f), Vec2(0.0f, 0.75f), Vec2(0.0f, 0.875f), Vec2(0.0f, 0.0f)),
};
static FriseSideTexture s_flippedSideTextures[FriseSide_Count] = {
    FriseSideTexture(0.125f, 0.0f, 1.0f,
        Vec2(1.0f, 0.625f), Vec2(1.0f, 0.5f), Vec2(0.5f, 0.625f), Vec2(0.5f, 0.5f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(0.5f, 0.625f), Vec2(0.0f, 0.75f), Vec2(0.0f, 0.625f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.25f, 1.0f,
        Vec2(0.5f, 0.5f), Vec2(0.0f, 0.5f), Vec2(0.5f, 0.625f), Vec2(0.0f, 0.625f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(0.0f, 0.75f), Vec2(0.5f, 0.875f), Vec2(0.0f, 0.875f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.25f, 0.125f, 1.0f,
        Vec2(0.5f, 1.0f), Vec2(1.0f, 1.0f), Vec2(0.5f, 0.875f), Vec2(1.0f, 0.875f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(1.0f, 0.75f), Vec2(0.5f, 0.625f), Vec2(1.0f, 0.625f), Vec2(0.0f, 0.0f)),
    FriseSideTexture(0.375f, 0.5f, -1.0f,
        Vec2(0.0f, 0.875f), Vec2(0.0f, 1.0f), Vec2(0.5f, 0.875f), Vec2(0.5f, 1.0f), Vec2(0.0f, 0.0f),
        Vec2(0.5f, 0.75f), Vec2(0.5f, 0.875f), Vec2(1.0f, 0.75f), Vec2(1.0f, 0.875f), Vec2(0.0f, 0.0f)),
};

void Frise::Unk2811F0(FriseEdges& edges, FriseEdgeRuns& runs)
{
    MakeEdges(edges);
    m_builder->m_unk8 = 0.5f;
    FitEdges(edges, 1);
    if (!m_builder->m_edgeCount)
        return;
    UpdateSides();
    if (!MakeSideRuns(edges, runs))
        return;
    Unk29B6CC(edges, runs);
    AddSides(edges, runs, m_builder->m_unk34_3 ? s_flippedSideTextures : s_sideTextures);
}

}  // namespace engine
