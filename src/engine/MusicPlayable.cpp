#include "MusicPlayable.h"

#include "Engine.h"
#include "MusicTrackPlayers.h"
#include "MusicTrackData.h"

namespace engine {

MusicPlayable::MusicPlayable() : m_scene(0), m_sound(0), m_isOpen(false) {}

MusicPlayable::~MusicPlayable() {}

void MusicPlayable::SetScene(SceneId scene) { m_scene = scene; }

void MusicPlayable::Open(const PlayRange& range, u32 set, Brick* brick)
{
    MusicTrackPlayers* players = GetSound()->m_trackPlayers;
    const MusicTrackData* data = Singleton<SceneDataManager>::s_instance->Get<MusicTrackData>(m_scene);
    m_sound = players->Open(set, data, range.m_tapeStart, Beat(range.m_start), Beat(range.m_start + range.m_length), 0,
                            brick, m_category, 0.0f);
    m_isOpen = true;
}

bbool MusicPlayable::IsSeekDone() { return IsReady(); }

bbool MusicPlayable::IsReady() { return GetSound()->m_trackPlayers->IsReady(m_sound) != 0; }

void MusicPlayable::Close() { GetSound()->m_trackPlayers->Stop(m_sound); }

bbool MusicPlayable::IsClosed() { return !m_isOpen; }

void MusicPlayable::Update(Beat beat)
{
    if (m_isOpen)
    {
        MusicTrackPlayers* players = GetSound()->m_trackPlayers;
        if (players->IsDone(m_sound))
        {
            players->Remove(m_sound);
            m_isOpen = false;
        }
    }
}

String8 MusicPlayable::GetDescription(const PlayRange& range)
{
    if (Singleton<SceneDataManager>::s_instance->Get<MusicTrackData>(m_scene))
        return Singleton<SceneDataManager>::s_instance->Get<MusicTrackData>(m_scene)->GetPath().GetName().CStr();
    return "No Wave";
}

}  // namespace engine
