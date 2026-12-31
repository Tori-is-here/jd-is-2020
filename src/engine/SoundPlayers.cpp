#include "SoundPlayer.h"
#include "SoundConfig.h"
#include "Engine.h"

namespace engine {

SoundPlayers::SoundPlayers() {}

SoundPlayers::~SoundPlayers()
{
    while (m_players.size())
    {
        SoundPlayer* player = m_players[0];
        m_players.erase(m_players.begin());
        delete player;
    }
}

void SoundPlayers::Init(const SoundConfig_Template& config)
{
    u32 i = 0;
    if (config.m_players.size())
    {
        for (; i < config.m_players.size(); ++i)
        {
            const SoundConfig_Template::Player& player = config.m_players[i];
            m_players.push_back(new (MemoryId_Sound) SoundPlayer(player.m_name, player.m_channelCount));
        }
    }
}

void SoundPlayers::Update(f32 seconds)
{
    for (Vector<SoundPlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Update(seconds);
}

void SoundPlayers::Pause()
{
    for (Vector<SoundPlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Pause();
}

void SoundPlayers::Resume()
{
    for (Vector<SoundPlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
        (*i)->Resume();
}

SoundPlayer* SoundPlayers::Find(StringId name)
{
    for (Vector<SoundPlayer*>::Iterator i = m_players.begin(); i != m_players.end(); ++i)
    {
        if ((*i)->GetName() == name)
            return *i;
    }
    return NULL;
}

}  // namespace engine
