#include "MusicSetPlayer.h"
#include "MusicTrackPlayer.h"
#include "SoundSetClip.h"

namespace engine {

// The samples of a second
static const f32 c_sampleRate = 48000.0f;

MusicSetPlayer::MusicSetPlayer(const StringId& name, u32 index, const StringId& bus, u32 trackCount)
    : m_current(0), m_playing(-1), m_name(name), m_bus(bus), m_trackCount(trackCount), m_volume(1.0f), m_unk68(0), m_unk6C(0), m_unk70(-1000),
      m_unk74(0), m_unk78(-1), m_seekState(SeekState_None), m_index(index), m_unkA0(0)
{
    m_tracks.Reserve(trackCount);
    u32 i = 0;
    if (trackCount)
    {
        for (; i < trackCount; ++i)
            m_tracks.push_back(NULL);
    }
    SoundThread::Get()->Add(this);
}

MusicSetPlayer::~MusicSetPlayer()
{
    for (u32 i = 0; i < m_tracks.size(); ++i)
        delete m_tracks[i];
    SoundThread::Get()->Remove(this);
}

void MusicSetPlayer::Update(f32 seconds)
{
    for (Tracks::Iterator i = m_tracks.begin(); i != m_tracks.end(); ++i)
    {
        if (*i)
            (*i)->Update(seconds);
    }
    MusicTrackPlayer* last = m_tracks[m_current];
    if (!last || last->IsStopped() || !last->IsPlaying())
        m_current = FindPlaying();
    MusicTrackPlayer* track = m_tracks[m_current];
    if (track && track->IsPlaying() && m_seekState == SeekState_None)
    {
        track->GetPosition(m_position, m_sequencer.GetTime());
        bbool isReady = track->GetState() == MusicTrackPlayer::State_Ready;
        if (isReady)
            m_playing = m_current;
        else
            m_playing = -1;
    }
    else
        m_playing = -1;
    if (m_seekState == SeekState_Waiting)
    {
        if (!m_sequencer.IsRunning())
        {
            MusicTrackPlayer* current = m_tracks[m_current];
            if (current)
            {
                u64 time = s64(c_sampleRate * current->GetTrackTime(m_seekBeat));
                m_sequencer.Start(time);
                for (u32 i = 0; i < m_tracks.size(); ++i)
                {
                    MusicTrackPlayer* player = m_tracks[i];
                    if (player)
                        player->Seek(m_seekBeat);
                }
                m_seekState = SeekState_Loading;
            }
        }
    }
    else if (m_seekState == SeekState_Loading)
    {
        bbool isReady = 1;
        for (u32 i = 0; i < m_tracks.size(); ++i)
        {
            if (m_tracks[i] && !m_tracks[i]->IsReady())
                isReady = 0;
        }
        if (isReady)
        {
            m_seekState = SeekState_None;
            m_seekBeat = Beat(0.0f);
        }
    }
    if (track)
    {
        f32 beat = track->GetTapeOffset() + m_position.m_beat.GetValue();
        for (u32 i = 0; i < m_clips.size(); ++i)
            m_clips[i]->Update(this, beat);
    }
    OnUpdated();
}

u32 MusicSetPlayer::Open(const MusicTrackData* data, const TapeBeat& tapeStart, const Beat& start, const Beat& end, u32 isNow, Brick* brick,
                         const String8& category, f32 fadeTime)
{
    u32 i = FindFree();
    MusicTrackPlayer* track = new (MemoryId_Sound) MusicTrackPlayer(this, 2, m_bus);
    m_tracks[i] = track;
    EndTracks(tapeStart);
    track->SetVolume(m_volume);
    u32 fadeLength = u32(c_sampleRate * fadeTime);
    s32 first = data->GetTrack().GetSample(start);
    if (first < 0)
        first = 0;
    if (fadeLength > u32(first))
        fadeLength = first;
    MusicTrackPlayer* last = FindTrack(tapeStart);
    if (last)
    {
        u64 offsetTime = last->GetEndTime() - (fadeLength + data->GetTrack().GetSample(TapeBeat(s32(start.GetValue()))));
        u64 time = last->GetEndTime() - fadeLength;
        track->Open(data, tapeStart, offsetTime, time, start, end, fadeLength, brick, category);
        last->FadeOut(fadeLength, isNow);
        m_sequencer.AddTrack(track, time);
    }
    else
    {
        s64 offset = -data->GetTrack().GetSample(TapeBeat(s32(start.GetValue())));
        u64 time;
        if (offset > 0)
            time = offset;
        else
            time = 0;
        track->Open(data, tapeStart, offset, time, start, end, fadeLength, brick, category);
        m_sequencer.Start(0);
        m_position.Set(start, data, brick);
        track->SetWaitingTime(time);
    }
    return i;
}

bbool MusicSetPlayer::IsReady(u32 track) const
{
    bbool isReady = 0;
    if (m_seekState == SeekState_None && m_tracks[track]->IsReady())
        isReady = 1;
    return isReady;
}

void MusicSetPlayer::Stop(u32 track)
{
    MusicTrackPlayer* player = m_tracks[track];
    m_sequencer.RemoveTrack(player);
    player->Stop();
    if (m_current == track)
        m_current = FindPlaying();
}

bbool MusicSetPlayer::IsDone(u32 track) const { return m_tracks[track]->IsDone(); }

void MusicSetPlayer::Remove(u32 track)
{
    delete m_tracks[track];
    m_tracks[track] = NULL;
}

void MusicSetPlayer::Reset()
{
    m_sequencer.Start(0);
    m_position.Set(Beat(0.0f), NULL, NULL);
    m_unk70 = -1000;
}

void MusicSetPlayer::Seek(const Beat& beat)
{
    m_seekState = SeekState_Waiting;
    m_seekBeat = beat;
    m_sequencer.Pause(0.0f, 0x10);
    s32 count = m_clips.size();
    for (s32 i = 0; i < count; ++i)
        m_clips[i]->Cancel();
    m_position.m_beat = beat;
}

void MusicSetPlayer::Pause(f32 time, u32 mask) { m_sequencer.Pause(time, mask); }

void MusicSetPlayer::Resume(f32 time, u32 mask) { m_sequencer.Resume(time, mask); }

bbool MusicSetPlayer::IsPlaying() const
{
    bbool isPlaying = 0;
    MusicTrackPlayer* track = m_tracks[m_current];
    if (track)
        isPlaying = track->IsPlaying();
    return isPlaying;
}

void MusicSetPlayer::End(TapeBeat beat, f32 fadeTime)
{
    EndTracks(beat);
    MusicTrackPlayer* track = FindTrack(beat);
    if (track)
        track->FadeOut(u32(c_sampleRate * fadeTime), 1);
}

bbool MusicSetPlayer::PlaySound(BaseSoundInstance* sound, u32 offset)
{
    MusicTrackPlayer* track = m_tracks[m_current];
    if (track)
    {
        m_sequencer.AddSound(sound, track->GetEndTime() - offset);
        return 1;
    }
    return 0;
}

bbool MusicSetPlayer::PlaySound(BaseSoundInstance* sound, Beat beat)
{
    f32 time = GetTime(beat);
    if (time < 0.0f)
        return 0;
    m_sequencer.AddSound(sound, s64(c_sampleRate * time));
    return 1;
}

void MusicSetPlayer::RemoveSound(BaseSoundInstance* sound) { m_sequencer.RemoveSound(sound); }

const MusicPosition& MusicSetPlayer::GetPosition() const { return m_position; }

f32 MusicSetPlayer::GetTime() const
{
    MusicTrackPlayer* track = m_tracks[m_current];
    return track ? track->GetTime() : 0.0f;
}

f32 MusicSetPlayer::GetTime(Beat beat) const
{
    for (u32 i = 0; i < m_tracks.size(); ++i)
    {
        MusicTrackPlayer* track = m_tracks[i];
        if (track && track->HasBeat(beat))
            return track->GetTime(beat);
    }
    return -1.0f;
}

u32 MusicSetPlayer::FindFree() const
{
    for (u32 i = 0; i < m_tracks.size(); ++i)
    {
        if (!m_tracks[i])
            return i;
    }
    return 0;
}

u32 MusicSetPlayer::FindPlaying() const
{
    for (u32 i = 0; i < m_tracks.size(); ++i)
    {
        if (m_tracks[i] && m_tracks[i]->IsPlaying())
            return i;
    }
    return 0;
}

MusicTrackPlayer* MusicSetPlayer::FindTrack(TapeBeat end)
{
    for (Tracks::Iterator i = m_tracks.begin(); i != m_tracks.end(); ++i)
    {
        MusicTrackPlayer* track = *i;
        if (track && track->EndsAt(end))
            return track;
    }
    return NULL;
}

void MusicSetPlayer::EndTracks(TapeBeat beat)
{
    for (Tracks::Iterator i = m_tracks.begin(); i != m_tracks.end(); ++i)
    {
        MusicTrackPlayer* track = *i;
        if (track)
            track->SetEnd(beat);
    }
    m_current = FindPlaying();
}

void MusicSetPlayer::Process() { m_sequencer.Process(); }

void MusicSetPlayer::AddTrack(MusicTrackPlayer* track, u64 time) { m_sequencer.AddTrack(track, time); }

void MusicSetPlayer::Add(SoundSetClipPlayer* clip) { m_clips.push_back(clip); }

void MusicSetPlayer::Remove(SoundSetClipPlayer* clip)
{
    s32 i = m_clips.FindIndex(clip);
    m_clips.erase(m_clips.begin() + i);
}

void MusicSetPlayer::RemoveClip(Brick* brick)
{
    if (m_position.m_brick == brick)
        m_position.Set(Beat(0.0f), NULL, NULL);
}

}  // namespace engine
