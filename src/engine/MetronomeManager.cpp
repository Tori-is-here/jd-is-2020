#include "MetronomeManager.h"
#include "Serializer.h"

namespace engine {

void MetronomeManager_Template::SerializeMembers(Serializer& serializer, u32 flags)
{
    serializer.SerializeU32(NULL, m_beatsPerMinute);
}

MetronomeManager::MetronomeManager()
{
    for (u32 i = 0; i < c_count; ++i)
        m_metronomes[i].Reset();
    SetTempo(120, 4, 4, 0);
}

MetronomeManager::~MetronomeManager()
{
    for (u32 i = 0; i < c_count; ++i)
        m_metronomes[i].Reset();
}

void MetronomeManager::Stop(u32 i) { m_metronomes[i].Stop(); }

bbool MetronomeManager::IsStopped(u32 i) const { return !m_metronomes[i].IsRunning(); }

void MetronomeManager::Start(u32 i) { m_metronomes[i].Start(); }

void MetronomeManager::Update(u32 i, f32 time) { m_metronomes[i].Update(time); }

void MetronomeManager::SetTempo(u32 beatsPerMinute, u32 beatsPerBar, u32 beatUnit, u32 i)
{
    m_metronomes[i].SetTempo(beatsPerMinute, beatsPerBar, beatUnit);
}

f32 MetronomeManager::GetPosition(bbool isOffsetInBeats, u32 i, f32 offset, f32 speed) const
{
    if (m_metronomes[i].IsRunning())
        return m_metronomes[i].GetPosition(isOffsetInBeats, offset, speed);
    return m_metronomes[0].GetPosition(isOffsetInBeats, offset, speed);
}

}  // namespace engine
