#include "AnimTree.h"

namespace engine {

void AnimTreeResult::Append(AnimTreeResult& x, f32 weight, bbool isMain, bbool isLargest)
{
    BlendTreeResult<AnimTreeResult>::Append(x, weight, isMain, isLargest);
    u32 count = x.m_entries.size();
    for (u32 i = 0; i < count; ++i)
    {
        Entry& entry = x.m_entries[i];
        entry.m_weight *= weight;
        entry.m_unk1C &= isLargest;
        entry.m_sendsEvents &= isMain;
        if (!entry.m_sendsEvents)
            entry.m_events.Clear();
        m_entries.push_back(entry);
    }
    if (isMain)
    {
        m_isFinished = x.m_isFinished;
        m_isLooped = x.m_isLooped;
        m_position = x.m_position;
    }
}

void AnimTreeResult::Add(const AnimTreeResult& x)
{
    BlendTreeResult<AnimTreeResult>::Add(x);
    u32 count = x.m_entries.size();
    for (u32 i = 0; i < count; ++i)
        m_entries.push_back(x.m_entries[i]);
}

}  // namespace engine
