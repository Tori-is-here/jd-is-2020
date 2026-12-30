#include "PleoPlayable.h"

#include "Engine.h"
#include "GameEvent.h"
#include "MusicTrackData.h"
#include "MusicVideoClock.h"
#include "VideoSystem.h"

namespace engine {

PleoPlayable::PleoPlayable()
    : m_path(Path::c_empty),
      m_url(String8::c_empty),
      m_channel(String8::c_empty),
      m_scene(0),
      m_isRelative(0),
      m_start(0.0f),
      m_clock(NULL),
      m_sender(NULL),
      m_hasSentError(0),
      m_isStarving(0)
{
}

PleoPlayable::~PleoPlayable()
{
    if (m_clock)
    {
        delete m_clock;
        m_clock = NULL;
    }
}

void PleoPlayable::Prepare(const VideoInfo& source)
{
    VideoInfo info(source);
    if (!(m_path == Path::c_empty))
        info.m_path = m_path;
    if (!m_url.IsEmpty())
    {
        info.m_url = m_url;
        info.m_bufferSize = GetDefaultReadSize();
    }
    if (!(m_channel == String8::c_empty))
        info.m_channel = m_channel;
    m_player.Init(m_clock, info);
}

void PleoPlayable::Open(const PlayRange& range, u32 set, PlayableClip* clip)
{
    m_clock = new (MemoryId_Video)
        MusicVideoClock(Singleton<SceneDataManager>::s_instance, m_scene, m_isRelative, m_start);
    const VideoInfo* info = Singleton<SceneDataManager>::s_instance->Get<VideoInfo>(m_scene);
    if (!info)
    {
        VideoInfo empty;
        Prepare(empty);
    }
    else
        Prepare(*info);

    f64 start = GetTime(Beat(range.m_start));
    if (start < 0.0)
        start = 0.0;
    f64 duration = GetTime(Beat(range.m_start) + Beat(range.m_length)) - start;
    m_player.Open(start, duration);
}

bbool PleoPlayable::IsReady()
{
    bbool isReady = 0;
    if (m_player.IsReady() || m_player.HasError())
        isReady = 1;
    return isReady;
}

void PleoPlayable::Start()
{
    if (!m_player.HasError())
        m_player.Play();
}

void PleoPlayable::Stop()
{
    if (!m_player.HasError())
        m_player.Stop();
}

void PleoPlayable::Close() { m_player.Close(); }

bbool PleoPlayable::IsClosed() { return m_player.IsClosed(); }

void PleoPlayable::Seek(Beat beat)
{
    if (!m_player.HasError())
        m_player.Seek(beat.GetValue());
}

bbool PleoPlayable::IsSeekDone() { return m_player.IsSeekDone(); }

void PleoPlayable::Update(Beat beat)
{
    m_player.Update(beat.GetValue());
    SendEvents();
}

String8 PleoPlayable::GetDescription(const PlayRange& range)
{
    const VideoInfo& info = m_player.GetInfo();
    if (!(info.m_url == String8::c_empty))
        return info.m_url;
    return info.m_path.GetName().CStr();
}

f64 PleoPlayable::GetTime(Beat beat)
{
    const MusicTrackData* data = Singleton<SceneDataManager>::s_instance->Get<MusicTrackData>(m_scene);
    if (data)
    {
        if (m_isRelative)
            return data->GetTrack().GetTime(beat + m_start) - data->GetTrack().GetTime(m_start);
        return data->GetTrack().GetVideoTime(beat);
    }
    return 0.0;
}

void PleoPlayable::SendEvents()
{
    if (!m_sender)
        return;
    if (&m_player.GetInfo() && m_player.GetInfo().m_file && !m_hasSentError && m_player.HasError())
    {
        EventPleoError event(m_player.GetError(), 1);
        m_sender->Send(&event);
        m_hasSentError = 1;
    }
    else if (!m_isStarving && m_player.IsStarving())
    {
        EventPleoStarving event(1);
        m_sender->Send(&event);
        m_isStarving = 1;
    }
    else if (m_isStarving && !m_player.IsStarving())
    {
        EventPleoStarving event(0);
        m_sender->Send(&event);
        m_isStarving = 0;
    }
}

void PleoPlayable::Reset() { Close(); }

}  // namespace engine
