#include "SoundConfig.h"
#include "MusicTrackPlayers.h"

namespace engine {

MusicTrackPlayers::MusicTrackPlayers(const SoundConfig_Template* config)
    : m_trackCount(0x100), m_currentSet(0), m_unk74(0), m_unk78(0), m_unk7C(TextureReference::c_none), m_unk80(TextureReference::c_none)
{
    for (u32 i = 0; i < config->m_musicSets.size(); ++i)
    {
        const SoundConfig_Template::MusicSet& set = config->m_musicSets[i];
        m_sets.push_back(new (MemoryId_Sound) MusicSetPlayer(StringId(set.m_name), i, StringId(set.m_bus), m_trackCount));
    }
}

MusicTrackPlayers::~MusicTrackPlayers()
{
    while (m_sets.size())
    {
        MusicSetPlayer* set = m_sets[0];
        m_sets.erase(m_sets.begin());
        delete set;
    }
}

void MusicTrackPlayers::Init() { m_starts.Init(); }

void MusicTrackPlayers::Update(f32 seconds)
{
    for (Vector<MusicSetPlayer*>::Iterator i = m_sets.begin(); i != m_sets.end(); ++i)
        (*i)->Update(seconds);
    m_starts.Update();
}

u32 MusicTrackPlayers::Open(u32 set, const MusicTrackData* data, const TapeBeat tapeStart, const Beat start, const Beat end, u32 isNow, Brick* brick,
                            const String8& category, f32 fadeTime)
{
    return set * m_trackCount + m_sets[set]->Open(data, TapeBeat(tapeStart), Beat(start), Beat(end), isNow, brick, category, fadeTime);
}

u32 MusicTrackPlayers::IsReady(u32 sound) { return m_sets[sound / m_trackCount]->IsReady(sound % m_trackCount); }

void MusicTrackPlayers::Stop(u32 sound) { m_sets[sound / m_trackCount]->Stop(sound % m_trackCount); }

bbool MusicTrackPlayers::IsDone(u32 sound) { return m_sets[sound / m_trackCount]->IsDone(sound % m_trackCount); }

void MusicTrackPlayers::Remove(u32 sound) { m_sets[sound / m_trackCount]->Remove(sound % m_trackCount); }

void MusicTrackPlayers::Reset(u32 set) { m_sets[set]->Reset(); }

void MusicTrackPlayers::Seek(u32 set, Beat beat) { m_sets[set]->Seek(Beat(beat)); }

void MusicTrackPlayers::PauseSet(u32 set)
{
    m_sets[set]->Pause(0.0f, 2);
    if (set == 1)
        m_currentSet = 0;
}

void MusicTrackPlayers::StartSet(u32 set)
{
    m_sets[set]->Resume(0.0f, 2);
    m_currentSet = set;
}

bbool MusicTrackPlayers::IsSetPlaying(u32 set) { return m_sets[set]->IsPlaying(); }

void MusicTrackPlayers::End(u32 set, TapeBeat beat, f32 fadeTime) { m_sets[set]->End(beat, fadeTime); }

bbool MusicTrackPlayers::PlaySound(BaseSoundInstance* sound, u32 set, u32 offset) { return m_sets[set]->PlaySound(sound, offset); }

bbool MusicTrackPlayers::PlaySound(BaseSoundInstance* sound, u32 set, Beat beat) { return m_sets[set]->PlaySound(sound, beat); }

void MusicTrackPlayers::RemoveSound(BaseSoundInstance* sound)
{
    for (Vector<MusicSetPlayer*>::Iterator i = m_sets.begin(); i != m_sets.end(); ++i)
        (*i)->RemoveSound(sound);
}

void MusicTrackPlayers::RemoveClip(Brick* brick)
{
    for (Vector<MusicSetPlayer*>::Iterator i = m_sets.begin(); i != m_sets.end(); ++i)
        (*i)->RemoveClip(brick);
}

const MusicPosition& MusicTrackPlayers::GetPosition(u32 set) const { return m_sets[set]->GetPosition(); }

const MusicPosition& MusicTrackPlayers::GetCurrentPosition() const { return m_sets[m_currentSet]->GetPosition(); }

f32 MusicTrackPlayers::GetTime(u32 set) const { return m_sets[set]->GetTime(); }

f32 MusicTrackPlayers::GetTime(u32 set, Beat beat) const { return m_sets[set]->GetTime(beat); }

f32 MusicTrackPlayers::GetTime(u32 set, TapeBeat beat) const {
    MusicSetPlayer* player = m_sets[set];
    return player->GetTime(Beat(beat.GetValue()));
}

void MusicTrackPlayers::Add(u32 set, SoundSetClipPlayer* clip) { m_sets[set]->Add(clip); }

void MusicTrackPlayers::Remove(u32 set, SoundSetClipPlayer* clip) { m_sets[set]->Remove(clip); }

}  // namespace engine
