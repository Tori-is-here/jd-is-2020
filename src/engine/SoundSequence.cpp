#include "SoundDescriptor.h"

#include "SoundComponent.h"

#include <stdlib.h>

namespace engine {

// At least min, and less than max
static inline u32 GetRandom(u32 min, u32 max) { return u32(min + (max - min) * (rand() / 32768.0)); }

template <class T>
static inline void Swap(T& a, T& b)
{
    T x = a;
    a = b;
    b = x;
}

SoundSequence::~SoundSequence() {}

u32 SoundSequence::GetNext()
{
    const SoundDescriptor_Template* descriptor = m_component->GetDescriptor();
    u32 count = descriptor->m_paths.size();
    if (!count)
        return u32(-1);
    if (count == 1)
        return 0;
    switch (descriptor->m_params.m_playMode)
    {
    case SoundParams::PlayMode_First:
        return 0;
    case SoundParams::PlayMode_Random:
        return GetRandom(0, count);
    case SoundParams::PlayMode_RandomOther:
    {
        u32 next = GetRandom(0, count);
        while (next == m_current)
            next = GetRandom(0, count);
        m_current = next;
        return next;
    }
    case SoundParams::PlayMode_Shuffle:
        if (m_current >= m_order.GetSize())
        {
            Shuffle(0, u32(-1));
            m_current = 0;
        }
        return m_order[m_current++];
    case SoundParams::PlayMode_Next:
        m_current = (m_current + 1) % m_order.GetSize();
        return m_order[m_current];
    case SoundParams::PlayMode_Sequence:
    {
        u32 first = descriptor->m_firstFiles.size();
        u32 last = first + descriptor->m_middleFiles.size();
        ++m_current;
        if (m_current >= last && descriptor->m_params.m_loops)
        {
            m_current = first;
            if (descriptor->m_middleMode == SoundDescriptor_Template::MiddleMode_Shuffle)
            {
                u32 previous = m_order[last - 1];
                Shuffle(first, last);
                // Not the same one twice
                u32& next = m_order[first];
                if (previous == next)
                    Swap(next, m_order[first + 1]);
            }
        }
        if (m_current < m_order.GetSize())
            return m_order[m_current];
        return u32(-1);
    }
    }
    return 0;
}

// Until the end if last is -1
void SoundSequence::Shuffle(u32 first, u32 last)
{
    if (last == u32(-1))
        last = m_order.GetSize();
    for (u32 i = first; i < last; ++i)
    {
        u32 other = GetRandom(i, last);
        u32 x = m_order[i];
        m_order[i] = m_order[other];
        m_order[other] = x;
    }
}

void SoundSequence::SkipMiddle()
{
    const SoundDescriptor_Template* descriptor = m_component->GetDescriptor();
    m_current = descriptor->m_firstFiles.size() + descriptor->m_middleFiles.size() - 1;
}

u32 SoundSequence::GetNextLast()
{
    const SoundDescriptor_Template* descriptor = m_component->GetDescriptor();
    u32 count = descriptor->m_lastFiles.size();
    if (!count)
        return u32(-1);
    ++m_current;
    if (m_current < descriptor->m_middleFiles.size() + count + descriptor->m_firstFiles.size())
        return m_order[m_current];
    return u32(-1);
}

void SoundSequence::Restart()
{
    const SoundDescriptor_Template* descriptor = m_component->GetDescriptor();
    if (descriptor->m_params.m_playMode == SoundParams::PlayMode_Sequence)
    {
        m_current = u32(-1);
        if (descriptor->m_middleMode == SoundDescriptor_Template::MiddleMode_Shuffle)
        {
            u32 first = descriptor->m_firstFiles.size();
            Shuffle(first, first + descriptor->m_middleFiles.size());
        }
        else if (descriptor->m_middleMode == SoundDescriptor_Template::MiddleMode_Random)
            m_current = GetRandom(0, descriptor->m_middleFiles.size()) - 1;
    }
}

StringId SoundSequence::GetCategory() const
{
    if (!(m_category == StringId::c_invalid))
        return m_category;
    if (m_component && m_component->GetDescriptor())
        return m_component->GetDescriptor()->m_category;
    return StringId::c_invalid;
}

}  // namespace engine
