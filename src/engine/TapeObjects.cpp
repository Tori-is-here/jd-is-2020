#include "Tape.h"

namespace engine {

TapeObjects::TapeObjects() { m_mutex.Init(); }

TapeObjects::~TapeObjects() { m_mutex.Shutdown(); }

void TapeObjects::Add(TapePlayer* player)
{
    ScopedLock lock(m_mutex);
    m_players.push_back(player);
}

void TapeObjects::Remove(TapePlayer* player)
{
    ScopedLock lock(m_mutex);
    m_players.Remove(player);
}

void TapeObjects::Find(const String8& name, Vector<TapePlayer*>& players) const
{
    for (u32 i = 0; i < m_players.size(); ++i)
    {
        if (m_players[i] && m_players[i]->GetTape() && m_players[i]->GetTape()->GetName().Equals(name, 1))
            players.push_back(m_players[i]);
    }
}

void TapeObjects::Remove(TapePlayable* playable) { m_playables.Remove(playable); }

}  // namespace engine
