#pragma inline_depth(7)
#include "Animation3DTree.h"

namespace engine {

void Animation3DTreeResult::Append(Animation3DTreeResult& x, f32 weight, bbool isMain)
{
    BlendTreeResult<Animation3DTreeResult>::Append(x, weight, isMain);
    u32 count = x.m_entries.size();
    for (u32 i = 0; i < count; ++i)
    {
        Entry& entry = x.m_entries[i];
        entry.m_weight *= weight;
        m_entries.push_back(entry);
    }
    if (isMain)
    {
        m_isFinished = x.m_isFinished;
        m_isLooped = x.m_isLooped;
        m_unk1C = x.m_unk1C;
    }
}

void Animation3DTreeResult::Add(const Animation3DTreeResult& x)
{
    BlendTreeResult<Animation3DTreeResult>::Add(x);
    u32 count = x.m_entries.size();
    for (u32 i = 0; i < count; ++i)
        m_entries.push_back(x.m_entries[i]);
}

}  // namespace engine
