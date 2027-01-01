#include "Frise.h"

namespace engine {

u32 Frise::FindPreviousInLoop(const FriseEdges& edges, u32 index) const
{
    u32 count = m_builder->m_edgeCount;
    for (u32 i = 0; i < count; ++i)
    {
        index = (index + count - 1) % count;
        if (edges[index].m_isUsed)
            break;
    }
    return index;
}

// If the picture has the same direction everywhere
inline bbool Frise::UseOneNormal(FriseConfig* config, FriseEdges& edges) const
{
    if (FLT_MAX == config->m_unk138)
        return 0;
    Vec2 normal = Rotate(Vec2::c_right, config->m_unk138);
    for (u32 i = 0; i < m_builder->m_edgeCount; ++i)
    {
        FriseEdge& edge = edges[i];
        edge.m_normal = normal;
        edge.m_bend = normal;
        edge.m_length = SquareRoot(GetSquaredLength(edge.m_vector));
        SetCorners(config, edge);
        edge.m_low = edge.m_startLow;
        edge.m_high = edge.m_startHigh;
    }
    return 1;
}

inline u32 GetLarger(const u32& a, const u32& b) { return a > b ? a : b; }

void Frise::FitEdges(FriseEdges& edges, bbool canCutLast)
{
    FriseConfig* config = GetConfig();
    if (!config || m_builder->m_edgeCount < 1)
        return;
    if (UseOneNormal(config, edges))
        return;

    f32 bendLength;
    f32 length = GetShortLength(config);
    bendLength = GetShortBendLength(config);
    if (m_builder->m_edgeCount == 1)
    {
        FriseEdge& edge = edges[0];
        edge.m_startLow = edge.m_position - edge.m_normal * edge.m_startSize * config->m_origin;
        edge.m_startHigh = AddPairs(edge.m_startLow, edge.m_normal * edge.m_startSize);
        edge.m_length = SquareRoot(Dot(edge.m_vector, edge.m_vector));
        if (IsBend(edges, config, 0, 0))
            length = bendLength;
        if (edge.m_length <= length)
        {
            edge.m_isCut = 1;
            edge.m_length = 0.0f;
            edge.m_from = 0.0f;
            edge.m_to = 0.0f;
            edge.m_endLow = edge.m_startLow;
            edge.m_endHigh = edge.m_startHigh;
        }
        else
        {
            edge.m_endLow = SubtractEach(edge.m_position + edge.m_vector, edge.m_normal * edge.m_endSize * config->m_origin);
            edge.m_endHigh = edge.m_endLow + edge.m_normal * edge.m_endSize;
        }
        edge.m_low = edge.m_startLow;
        edge.m_high = edge.m_startHigh;
        edge.m_bend = edge.m_normal;
        edge.m_angle = 0.0f;
    }
    else
    {
        f32 size = config->m_unk120 * m_builder->m_unk1C.m_x;
        u32 index = 1;
        u32 previous = 0;
        f32 cos;
        // The edge before each one that is left
        u32* list = static_cast<u32*>(operator new(m_builder->m_unk4 * sizeof(u32), MemoryId_Frise));
        memset(list, 0, m_builder->m_unk4 * sizeof(u32));
        u32 steps = 0;
        u32 limit = GetLarger(100, m_builder->m_edgeCount * m_builder->m_edgeCount);
        bbool isChanged = 0;
        bbool canSplit = 1;
        do
        {
            isChanged = 0;
            for (; index < m_builder->m_edgeCount; ++index)
            {
                if (++steps > limit)
                    break;
                if (!edges[index].m_isUsed)
                    continue;
                FriseEdge& edge = edges[index];
                FriseEdge& last = edges[previous];
                if (!BendEdge(config, edge, last, size, cos))
                {
                    RemoveEdge(edges, index, previous, list[previous]);
                    GoBack(index, previous, list);
                    isChanged = 1;
                    break;
                }
                if (SplitEdge(edges, config, index, previous))
                {
                    GoBack(index, previous, list);
                    isChanged = 1;
                    break;
                }
                if (CutEdges(edge, last, cos))
                {
                    RemoveEdge(edges, index, previous, list[previous]);
                    GoBack(index, previous, list);
                    isChanged = 1;
                    break;
                }
                UpdateLength(last);
                if (!m_points.IsLoop() || previous)
                {
                    f32 minimum = GetMinimum(edges, config, index, previous, length, bendLength);
                    if (IsTooShort(edges, last, edge, previous - 1, minimum) || last.m_isCut)
                    {
                        if (0.0f == edge.m_angle)
                        {
                            RemoveEdge(edges, index, previous, list[previous]);
                            GoBack(index, previous, list);
                            isChanged = 1;
                            break;
                        }
                        if (AverageScale(edge, last))
                        {
                            last.m_isCut = 1;
                            GoBack(index, previous, list);
                            isChanged = 1;
                            break;
                        }
                        JoinEdge(edges, previous, index);
                    }
                }
                list[index] = previous;
                previous = index;
            }

            if (!isChanged && m_points.IsLoop() && CountEdges(edges) > 1)
            {
                // The first edge comes after the last one
                index = 0;
                FriseEdge& last = edges[previous];
                FriseEdge& edge = edges[0];
                bbool isRemoved = 0;
                if (steps > limit)
                {
                    edges.clear();
                    m_builder->m_edgeCount = 0;
                }
                else if (!BendEdge(config, edge, last, size, cos))
                {
                    isChanged = 1;
                    isRemoved = 1;
                }
                else if (canSplit && SplitEdge(edges, config, index, previous))
                {
                    isChanged = 1;
                    canSplit = 0;
                }
                else if (CutEdges(edge, last, cos))
                {
                    isChanged = 1;
                    isRemoved = 1;
                }
                else
                {
                    UpdateLength(last);
                    f32 minimum = GetMinimum(edges, config, index, previous, length, bendLength);
                    if (IsTooShort(edges, last, edge, previous - 1, minimum) || last.m_isCut)
                    {
                        if (0.0f == edge.m_angle)
                        {
                            isChanged = 1;
                            isRemoved = 1;
                        }
                        else if (!HasSameScale(edge, last))
                        {
                            isChanged = 1;
                            last.m_scale = edge.m_scale;
                            last.m_isCut = 1;
                        }
                        else
                        {
                            last.m_to = last.m_from;
                            last.m_isCut = 1;
                            last.m_length = 0.0f;
                        }
                    }
                }

                if (isChanged)
                {
                    if (isRemoved)
                    {
                        u32 before = list[previous];
                        if (before)
                            RemoveEdge(edges, previous, before, list[before]);
                        else
                        {
                            edges.clear();
                            isChanged = 0;
                            m_builder->m_edgeCount = 0;
                        }
                        index = list[previous];
                    }
                    else
                        index = previous;
                    previous = list[index];
                }
                else
                {
                    UpdateLength(edge);
                    if (!Unk27BF78(last) && edges.size() > 1)
                    {
                        f32 minimum = length;
                        if (IsBend(edges, config, 0, previous))
                            minimum = bendLength;
                        u32 second = 1;
                        FindNext(edges, second);
                        FriseEdge& next = edges[second];
                        bbool areCut = CountCutEdges(edges) >= (CountEdges(edges) - 1);
                        if (IsTooShort(edges, edge, next, previous - 1, minimum) || areCut)
                        {
                            edge.m_isCut = 1;
                            edge.m_length = 0.0f;
                            edge.m_to = edge.m_from;
                        }
                    }
                }
            }
        } while (isChanged);
        ::operator delete(list);

        if (!m_points.IsLoop())
        {
            u32 first = 0;
            if (FindNext(edges, first))
            {
                FriseEdge& edge = edges[first];
                edge.m_bend = edge.m_normal;
                edge.m_low = edge.m_startLow;
                edge.m_high = edge.m_startHigh;
                edge.m_angle = 0.0f;
            }
            s32 end = m_builder->m_edgeCount - 1;
            if (FindPrevious(edges, end))
            {
                FriseEdge& edge = edges[end];
                if (end == first)
                {
                    SetCorners(config, edge);
                    edge.m_low = edge.m_startLow;
                    edge.m_high = edge.m_startHigh;
                }
                UpdateLength(edge);
                if (IsBend(edges, config, 0, 0))
                    length = bendLength;
                if (canCutLast && edge.m_length <= length)
                {
                    if (0.0f == edge.m_angle)
                        edge.m_isUsed = 0;
                    else
                    {
                        edge.m_isCut = 1;
                        edge.m_length = 0.0f;
                        edge.m_to = edge.m_from;
                    }
                }
            }
        }
    }
    FinishEdges(config, edges);
}

}  // namespace engine
