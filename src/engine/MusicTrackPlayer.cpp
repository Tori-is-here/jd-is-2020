#include "MusicTrackPlayer.h"
#include "Engine.h"
#include "FloatMath.h"
#include "Map.h"
#include "MusicSetPlayer.h"
#include "SoundResource.h"
#include "WiiVoice.h"

namespace engine {

// The samples of a second
static const f64 c_sampleRate = 48000.0;

u32 MusicTrackPlayer::s_count;

static inline TextureReference GetReference(const Path& path)
{
    Resources* resources = GetResources();
    return resources->GetReference(ResourceType_MusicTrack, path);
}

template <class T>
static inline f32 GetRatio(T a, T b)
{
    f32 result = f32(a) / f32(b);
    return result;
}

static inline f32 GetVolume(Map<FadeCurveId, FadeCurve*>* curves, FadeCurveId id, f32 x)
{
    Map<FadeCurveId, FadeCurve*>* all = curves;
    const FadeCurveId key = id;
    return (*all->Find(key)).m_second->GetValue(x);
}

MusicTrackPlayer::MusicTrackPlayer(MusicSetPlayer* set, u32 channels, StringId bus)
    : m_stream(channels), m_position(16, Position(0, 0.0f)), m_data(NULL), m_brick(NULL), m_tapeStart(0), m_offset(0), m_start(0.0f), m_end(0.0f),
      m_startSample(0), m_endSample(0), m_length(0), m_fadeInLength(0), m_fadeOutLength(0), m_fadeOutEnd(0), m_pitch(1.0f), m_sampleRate(1),
      m_state(State_None), m_playState(PlayState_None), m_isStarted(0), m_isStopped(0), m_isOpen(0), m_busName(bus), m_voice(channels),
      m_isVoiceOpen(0), m_hasMemory(0), m_isInSequencer(0), m_waitingTime(-1), m_set(set), m_unk68C(0)
{
    ++s_count;
    m_bus.SetParent(GetSound()->GetBus(bus));
    SetState(State_None);
}

MusicTrackPlayer::~MusicTrackPlayer()
{
    --s_count;
    if (m_hasMemory)
        m_voice.Free();
}

void MusicTrackPlayer::Open(const MusicTrackData* data, const TapeBeat tapeStart, s64 offset, u64 startTime, Beat start, Beat end, u32 fadeInLength,
                            Brick* brick, const String8& category)
{
    m_tapeStart = tapeStart.GetValue();
    m_data = data;
    m_brick = brick;
    m_offset = offset;
    m_start = start;
    m_end = end;
    m_fadeInLength = fadeInLength;
    m_fadeOutLength = 0;
    m_waitingTime = -1;
    m_bus.SetVolume(data->GetVolume(), 0.0f);
    if (category != String8(""))
    {
        m_bus.SetParent(GetSound()->GetBus(category));
        m_busName = StringId(category);
    }
    m_startSample = data->GetTrack().GetSample(start);
    m_endSample = data->GetTrack().GetSample(end);
    m_fadeOutEnd = m_endSample;
    Position position(startTime);
    m_position.Set(position);
    m_file = GetReference(m_data->GetPath());
    if (m_file.IsValid())
        GetResources()->StartLoading(m_file);
    SetState(State_Loading);
    SetPlayState(PlayState_Waiting);
}

bbool MusicTrackPlayer::IsReady() const { return m_state == State_Ready; }

void MusicTrackPlayer::Seek(Beat beat)
{
    s32 tapeStart;
    const MusicTrackData* data = m_data;
    s32 endSample = m_endSample;
    s32 fadeOutEnd = m_fadeOutEnd;
    tapeStart = m_tapeStart;
    s64 offset = m_offset;
    Beat start = m_start;
    Beat end = m_end;
    s32 sample = data->GetTrack().GetSample(beat) - 3840;
    f32 first = data->GetTrack().GetBeat(sample);
    if (m_state != State_None)
    {
        Stop();
        while (!IsDone())
            Update(0.0f);
    }
    Open(data, TapeBeat(tapeStart), sample, 0, first, end, 0, m_brick, String8(""));
    m_start = start;
    m_offset = offset;
    m_endSample = endSample;
    m_fadeOutEnd = fadeOutEnd;
    m_waitingTime = s64(c_sampleRate * GetTrackTime(Beat(0.0f)));
}

void MusicTrackPlayer::Stop()
{
    m_voice.StopSynchronizing();
    if (m_isStarted)
    {
        m_voice.Close();
        m_isStarted = 0;
        m_stream.SetListener(NULL);
    }
    m_stream.Close();
    m_isStopped = 0;
    m_isOpen = 0;
    SetState(State_Stopping);
    SetPlayState(PlayState_None);
}

bbool MusicTrackPlayer::IsDone() { return m_state == State_None && m_voice.IsFree() && !m_isInSequencer.IsSet(); }

void MusicTrackPlayer::Update(f32 seconds)
{
    bbool isChanged = 0;
    bbool isFirst = 0;
    switch (m_state)
    {
    case State_Loading:
    {
        SoundResource* file = reinterpret_cast<SoundResource*>(m_file.Get());
        if (file->GetState() == ResourceState_Failed)
        {
            SetState(State_Ready);
            break;
        }
        if (!file->IsLoaded())
            return;
        if (m_start >= m_end)
        {
            SetState(State_Ready);
            break;
        }
        if (s_count > 16 && !m_isOpen)
            break;
        if (!m_voice.IsOpen() && !m_isOpen)
        {
            m_isOpen = 1;
            m_sampleRate = file->GetSampleRate();
            m_length = s64(file->GetSampleCount()) * 48000 / m_sampleRate;
            u32 first = m_startSample > 0 ? m_startSample : 0;
            if (first > u32(m_length - 1))
                first = m_length - 1;
            m_stream.Open(file, &m_voice, first, m_data);
            VoiceParams params(1, 1, 0, 0.0f);
            if (!m_hasMemory)
            {
                AllocateVoice();
                m_hasMemory = 1;
            }
            m_isVoiceOpen = m_voice.Open(file->GetFile(), params);
            m_voice.SetBus(&m_bus);
            m_voice.SetPitch(m_pitch);
            SoundOutput::Get()->m_mixer->Add(&m_voice);
            m_voice.SetSource(&m_stream);
            m_voice.Pause();
            m_stream.SetListener(NULL);
            m_voice.SetOwner(this);
            u32 outputs = 1;
            SoundBus* bus = GetSound()->GetBus(m_busName);
            if (bus)
                outputs = static_cast<NamedSoundBus*>(bus)->GetMainOutput();
            outputs |= GetSound()->m_outputs;
            m_voice.SetOutputs(outputs);
            isChanged = 1;
            isFirst = 1;
        }
        if (m_stream.IsEmpty())
        {
            SetState(State_Ready);
            return;
        }
        m_stream.Unk0C(1);
        if (m_stream.Unk28())
        {
            isChanged = 1;
            isFirst = 1;
            SetState(State_Ready);
            if (m_waitingTime != u64(-1))
            {
                m_set->AddTrack(this, m_waitingTime);
                m_waitingTime = -1;
            }
        }
        break;
    }
    case State_Ready:
        if (m_isVoiceOpen)
            isChanged = 1;
        break;
    case State_Stopping:
        m_stream.Unk0C(0);
        if (!m_stream.IsClosed())
            break;
        if (m_isVoiceOpen)
        {
            m_voice.Unk28();
            m_voice.Unk5D64A0();
            m_isVoiceOpen = 0;
        }
        m_stream.Reset();
        Position none(0);
        m_position.Set(none);
        m_startSample = 0;
        m_endSample = 0;
        m_offset = 0;
        GetResources()->StopLoading(m_file);
        GetResources()->ReleaseReference(m_file);
        m_file = TextureReference::c_none;
        SetState(State_None);
        break;
    }
    if (IsPlaying())
    {
        m_stream.Unk0C(1);
        isChanged = 1;
        Position position = m_position.Get();
        Beat beat = m_data->m_track.GetBeat(position.m_frame - m_offset);
        if (beat > m_end)
        {
            m_voice.Close();
            m_isStarted = 0;
            m_isStopped = 1;
            SetPlayState(PlayState_None);
            m_stream.SetListener(NULL);
        }
    }
    if (GetSound()->m_haveOutputsChanged)
    {
        isFirst = 1;
        u32 outputs = 1;
        SoundBus* bus = GetSound()->GetBus(m_busName);
        if (bus)
            outputs = static_cast<NamedSoundBus*>(bus)->GetMainOutput();
        outputs |= GetSound()->m_outputs;
        m_voice.SetOutputs(outputs);
    }
    if (isChanged || isFirst)
    {
        UpdateVolume();
        m_voice.Update();
        m_voice.Unk1C(isFirst);
    }
}

bbool MusicTrackPlayer::IsPlaying() { return IsActive() && GetState() == State_Ready; }

void MusicTrackPlayer::SetEnd(TapeBeat end)
{
    if (m_state == State_None)
        return;
    Beat beat = Beat(f32(end.GetValue() - m_tapeStart) + m_start.GetValue());
    if (beat < m_start)
        beat = m_start;
    if (beat < m_end)
    {
        m_end = beat;
        m_endSample = m_data->GetTrack().GetSample(m_end);
        if (m_start >= m_end)
            m_stream.Close();
    }
}

bbool MusicTrackPlayer::EndsAt(TapeBeat beat) const
{
    if (m_state == State_None)
        return 0;
    if (m_start == m_end)
        return 0;
    s32 first = s32(m_start.GetValue());
    s32 last = s32(m_end.GetValue());
    return beat.GetValue() == m_tapeStart + (last - first);
}

void MusicTrackPlayer::FadeOut(u32 length, bbool isNow)
{
    Position position = m_position.Get();
    s32 sample = position.m_frame - m_offset;
    if (sample < s32(m_fadeOutEnd - m_fadeOutLength))
    {
        u32 left = m_endSample - sample;
        m_fadeOutLength = length;
        if (length > left)
            m_fadeOutLength = left;
        if (isNow)
            m_fadeOutEnd = sample + m_fadeOutLength;
        else
            m_fadeOutEnd = m_endSample;
    }
}

void MusicTrackPlayer::Start()
{
    if (m_state == State_Ready)
    {
        SetPlayState(PlayState_Playing);
        m_voice.Start();
        m_isStarted = 1;
    }
    else
    {
        m_voice.Unk38();
        m_isStarted = 0;
        m_isStopped = 1;
        SetPlayState(PlayState_None);
        m_stream.SetListener(NULL);
    }
}

s64 MusicTrackPlayer::GetEndTime() const { return m_offset + m_endSample; }

f32 MusicTrackPlayer::GetTime() const
{
    Position position = m_position.Get();
    return s64(position.m_frame) / c_sampleRate;
}

bbool MusicTrackPlayer::HasBeat(Beat beat)
{
    s32 start = GetTapeStart();
    s32 end = GetTapeEnd();
    return beat >= Beat(start) && beat < Beat(end);
}

f32 MusicTrackPlayer::GetTime(Beat beat)
{
    f32 time = m_data->GetTrack().GetTime(beat - Beat(m_tapeStart) + m_start);
    f32 start = m_data->GetTrack().GetTime(Beat(0.0f));
    f32 offset = m_offset / c_sampleRate;
    return offset + time - start;
}

f32 MusicTrackPlayer::GetTrackTime(Beat beat)
{
    f32 time = m_data->GetTrack().GetTime(beat);
    f32 start = m_data->GetTrack().GetTime(Beat(0.0f));
    f32 offset = m_offset / c_sampleRate;
    return offset + time - start;
}

void MusicTrackPlayer::SetPitch(f32 x)
{
    if (m_voice.IsOpen())
        m_voice.SetPitch(x);
    m_pitch = x;
}

void MusicTrackPlayer::PauseVoice() { m_voice.Unk3C(); }

void MusicTrackPlayer::ResumeVoice() { m_voice.Unk40(); }

void MusicTrackPlayer::SetPosition(u64 frame) { m_position.Set(Position(frame)); }

void MusicTrackPlayer::UpdateVolume()
{
    f32 volume = 0.0f;
    Position position = m_position.Get();
    s64 frame = position.m_frame - m_offset;
    s32 sample = frame;
    s32 fadeInLength = m_fadeInLength;
    if (sample >= m_startSample && sample <= m_fadeOutEnd)
    {
        volume = 1.0f;
        s32 played = sample - m_startSample;
        if (played < fadeInLength && fadeInLength > 0)
        {
            volume = Min(volume, SquareRoot(GetRatio(played, fadeInLength)));
        }
        if (sample > s32(m_fadeOutEnd - m_fadeOutLength) && m_fadeOutLength)
        {
            volume = Min(volume, SquareRoot(GetRatio(u32(m_fadeOutEnd - sample), m_fadeOutLength)));
        }
        TapeBeat length = m_data->GetTrack().GetFadeIn().m_length;
        bbool hasLength = length > TapeBeat(0);
        if (hasLength || m_data->GetTrack().HasFadeIn())
        {
            s32 first = m_data->m_track.GetSample(m_data->m_track.GetStart());
            s32 last = m_data->m_track.GetSample(m_data->m_track.GetStart() + length);
            if (sample < last)
            {
                s32 count = last - first;
                if (count > 0)
                {
                    f32 x = Clamp(GetRatio(sample - first, count), 0.0f, 1.0f);
                    volume *= GetVolume(GetSound()->m_curves, m_data->GetTrack().GetFadeIn().m_curve, x);
                }
                else
                    volume = 0.0f;
            }
        }
        length = m_data->GetTrack().GetFadeOut().m_length;
        hasLength = length > TapeBeat(0);
        if (hasLength || m_data->GetTrack().HasFadeOut())
        {
            s32 first = m_data->m_track.GetSample(m_data->m_track.GetEnd() - length);
            s32 last = m_data->m_track.GetSample(m_data->m_track.GetEnd());
            if (sample > first)
            {
                s32 count = last - first;
                if (count > 0)
                {
                    f32 x = Clamp(GetRatio(sample - first, count), 0.0f, 1.0f);
                    volume *= GetVolume(GetSound()->m_curves, m_data->GetTrack().GetFadeOut().m_curve, 1.0f - x);
                }
                else
                    volume = 0.0f;
            }
        }
    }
    f32 offset = 0.0f;
    f32 decibels = ToDecibels(volume);
    f32 trackVolume = m_data->GetVolume();
    m_bus.SetVolume(offset + (trackVolume + decibels), 0.0f);
}

void MusicTrackPlayer::SetState(State x) { m_state = x; }

void MusicTrackPlayer::SetPlayState(PlayState x) { m_playState = x; }

void MusicTrackPlayer::AllocateVoice() { m_voice.Allocate(SoundOutput::Get()->GetBufferSize(2, m_stream.GetChannelCount())); }

void MusicTrackPlayer::GetPosition(MusicPosition& position, u64 time)
{
    position.Set(m_data->GetTrack().GetBeat(s32(time - m_offset) + 3840), m_data, m_brick);
}

void MusicTrackPlayer::SetWaitingTime(u64 x) { m_waitingTime = x; }

}  // namespace engine
