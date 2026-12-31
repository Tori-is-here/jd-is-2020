#include "SceneData.h"

#include "BrickPlayer.h"
#include "BrickProviderLibrary.h"
#include "Engine.h"
#include "MusicTrackPlayers.h"

namespace engine {

SceneDataManager::SceneDataManager()
{
    m_library = new (MemoryId_Brick) BrickProviderLibrary;
    for (u32 i = 0; i < c_setCount; ++i)
        m_players[i] = new (MemoryId_Brick) BrickPlayer(i);
}

SceneDataManager::~SceneDataManager()
{
    delete m_library;
    m_library = NULL;
    for (u32 i = 0; i < c_setCount; ++i)
    {
        delete m_players[i];
        m_players[i] = NULL;
    }
}

void SceneDataManager::Update()
{
    for (u32 i = 0; i < c_setCount; ++i)
        m_players[i]->Update();
}

void SceneDataManager::SetChannelUser(SceneId scene, u32 channel, BrickProvider* user)
{
    m_library->SetUser(scene, channel, user);
}

void SceneDataManager::RemoveChannelUser(SceneId scene, u32 channel, BrickProvider* user)
{
    m_library->RemoveUser(scene, channel);
}

BrickProvider* SceneDataManager::GetChannelUser(SceneId scene, u32 channel) { return m_library->GetUser(scene, channel); }

void SceneDataManager::AddListener(EventListener* listener) { m_library->AddListener(EventBrickProvider::c_id, listener); }

void SceneDataManager::RemoveListener(EventListener* listener)
{
    m_library->RemoveListener(EventBrickProvider::c_id, listener);
}

void SceneDataManager::RemovePlayable(u32 set, Playable* playable)
{
    Vector<Playable*> playables;
    playables.push_back(playable);
    m_players[set]->RemovePlayables(playables);
}

void SceneDataManager::RemovePlayables(u32 set, const Vector<Playable*>& playables)
{
    m_players[set]->RemovePlayables(playables);
}

bbool SceneDataManager::IsReady(u32 set) { return m_players[set]->IsReady(); }

void SceneDataManager::Start(u32 set) { m_players[set]->Start(); }

void SceneDataManager::Pause(u32 set) { m_players[set]->Pause(); }

bbool SceneDataManager::IsStarted(u32 set) const { return m_players[set]->IsStarted(); }

const TapeTime& SceneDataManager::GetTime(u32 set) const { return m_players[set]->GetTime(); }

TapeBeat SceneDataManager::GetTapeBeat(u32 set) const
{
    TapeBeat beat = m_players[set]->GetTime().m_musicStart + TapeBeat(m_players[set]->GetTime().m_beat.GetValue());
    return beat > 0 ? beat : TapeBeat(0);
}

Beat SceneDataManager::GetBeat(u32 set) const
{
    Beat beat = Beat(m_players[set]->GetTime().m_musicStart.GetValue()) + Beat(m_players[set]->GetTime().m_beat);
    return beat > 0.0f ? beat : Beat(0.0f);
}

f32 SceneDataManager::GetSeconds(u32 set) const
{
    f32 time = GetSound()->m_trackPlayers->GetTime(set, GetBeat(set));
    return time > 0.0f ? time : 0.0f;
}

void SceneDataManager::Reset(u32 set)
{
    m_players[set]->Reset();
    GetSound()->m_trackPlayers->Reset(set);
}

bbool SceneDataManager::IsPlaying(SceneId scene, bbool all)
{
    for (u32 i = 0; i < c_setCount; ++i)
    {
        if (m_players[i]->IsPlaying(scene, all))
            return 1;
    }
    return 0;
}

void SceneDataManager::Stop(SceneId scene)
{
    for (u32 i = 0; i < c_setCount; ++i)
        m_players[i]->Stop(scene);
}

void SceneDataManager::Resume()
{
    for (u32 i = 0; i < c_setCount; ++i)
        m_players[i]->Resume();
}

void SceneDataManager::Suspend()
{
    for (u32 i = 0; i < c_setCount; ++i)
        m_players[i]->Suspend();
}

bool SceneDataManager::IsSystemPaused() const { return m_players[0]->IsSystemPaused(); }

void SceneDataManager::Seek(u32 set, Beat beat) { m_players[set]->Seek(beat); }

bbool SceneDataManager::HasBricks(u32 set) const { return m_players[set]->HasBricks(); }

void SceneDataManager::UpdateSound() { GetSound()->Update(); }

}  // namespace engine
