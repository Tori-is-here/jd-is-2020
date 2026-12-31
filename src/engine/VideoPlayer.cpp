#include "VideoPlayer.h"

#include "Engine.h"
#include "VideoConsumer.h"
#include "VideoManager.h"
#include "VideoStreamCreator.h"
#include "../videodecoder/Clock.h"
#include "../videodecoder/Facade.h"

extern "C" int stricmp(const char* a, const char* b);

namespace engine {

String8 GetPlatformName(const u32& platform);

static inline u32 GetPlatform() { return 5; }

// Gives the clock of the game to the decoder
class VideoClockAdapter : public videodecoder::Clock {
public:
    VideoClockAdapter(VideoClock* const& clock) : m_clock(clock) {}
    virtual void Release();
    virtual double GetTime();

private:
    VideoClock* m_clock;
};

class VideoClockCreator : public videodecoder::ClockCreator {
public:
    VideoClockCreator(VideoClock* clock) : m_clock(clock) {}
    virtual videodecoder::Clock* Create();

private:
    VideoClock* m_clock;
};

VideoInfo::VideoInfo()
    : m_path(GetUnk300()->m_paths.Find("pleoplaceholder")),
      m_url(String8::c_empty),
      m_file(NULL),
      m_channel("MainChannel"),
      m_loadsFirst(0),
      m_hasAlpha(0),
      m_audio(VideoConsumerSettings::Audio_On),
      m_loops(0),
      m_downloads(0),
      m_bufferSize(GetDefaultBufferSize())
{
}

inline bbool VideoPlayer::IsOpen()
{
    return GetVideos()->GetDecoder()->IsVideoClipOpen(m_clip) && m_consumer->Unk10();
}

inline bbool VideoPlayer::IsRemoved() const
{
    return GetVideos()->GetDecoder()->IsVideoClipRemoved(m_clip) && !m_consumer->Unk10();
}

VideoPlayer::VideoPlayer() : m_clip(videodecoder::DecoderHandle::Invalid()), m_consumer(NULL), m_clock(NULL) {}

VideoPlayer::~VideoPlayer() {}

void VideoPlayer::Init(VideoClock* clock, const VideoInfo& info)
{
    m_clock = clock;
    m_info = info;

    // Uses the file that was made for the platform
    String8 extension = info.m_path.GetExtension();
    if (extension.IsEmpty() || (extension.Equals("webm") && !info.m_path.IsWritable()))
    {
        m_info.m_path = info.m_path.WithExtension(GetPlatformName(GetPlatform()) + String8(".webm"));
        if (GetConfig()->m_capture.m_enabled)
        {
            if (GetConfig()->m_capture.m_unk30)
                m_info.m_path = info.m_path.WithExtension(".hd.webm");
            else
                m_info.m_path = Path("", 0);
        }
    }
    else
        m_info.m_path = info.m_path;
}

void VideoPlayer::Open(f64 start, f64 duration)
{
    VideoStreamCreator creator(m_info.m_path, m_info.m_url, m_info.m_loadsFirst, m_info.m_downloads);
    AdaptiveVideoStreamCreator adaptiveCreator(m_info.m_file, m_info.m_loadsFirst, m_info.m_downloads);
    videodecoder::InStreamCreator* streamCreator = &creator;
    if (m_info.m_file)
        streamCreator = &adaptiveCreator;
    VideoClockCreator clockCreator(m_clock);

    u32 flags = m_info.m_loops ? videodecoder::VideoClipFlag_Loop : 0;
    videodecoder::VideoClipParams params;
    params.m_streamCreator = streamCreator;
    params.m_clockCreator = &clockCreator;
    params.m_info.m_startTime = start;
    params.m_info.m_duration = duration;
    params.m_info.m_unk10 = 0;
    params.m_info.m_flags = flags;
    params.m_info.m_type = videodecoder::VideoClipType_WebM;
    videodecoder::DecoderConfig config;
    SetDefaults(config);
    config.m_loadBuffering.m_bufferSize = m_info.m_bufferSize;
    m_clip = GetVideos()->GetDecoder()->AddVideoClip(params, &config);

    VideoConsumerSettings settings;
    settings.m_hasAlpha = m_info.m_hasAlpha;
    settings.m_name = m_info.m_channel;
    settings.m_audio = m_info.m_audio;
    settings.m_soundType = m_info.m_soundType;
    m_consumer = CreateVideoConsumer(settings);
    GetVideos()->AddPlayer(StringId(m_info.m_channel), m_consumer);
    GetVideos()->GetDecoder()->BindConsumer(m_clip, m_consumer);
    GetVideos()->GetDecoder()->Query(m_clip, 1, NULL);
}

bbool VideoPlayer::IsReady() { return IsOpen() && m_consumer->IsReady(); }

void VideoPlayer::Play()
{
    m_clock->Start();
    m_consumer->Unk31E0A8();
    GetVideos()->ShowPlayer(StringId(m_info.m_channel), m_consumer);
    GetVideos()->GetDecoder()->Query(m_clip, 2, NULL);
}

void VideoPlayer::Stop()
{
    m_consumer->Unk31E0BC();
    m_clock->Stop();
    GetVideos()->HidePlayer(StringId(m_info.m_channel), m_consumer);
}

void VideoPlayer::Close()
{
    // The decoder can't close the video while its thread is suspended
    Vector<Thread*> threads = GetThreadManager()->GetThreads();
    for (Vector<Thread*>::Iterator i = threads.begin(); i != threads.end(); ++i)
    {
        Thread* thread = *i;
        const char* name = thread->GetName();
        if (thread->IsRunning() && stricmp(name, "VPDecoderThread") == 0)
            thread->Resume();
    }
    GetVideos()->GetDecoder()->UnbindConsumer(m_clip);
    GetVideos()->GetDecoder()->RemoveVideoClip(m_clip);
    GetVideos()->GetDecoder()->Update();
}

bbool VideoPlayer::IsClosed() const { return m_clip == videodecoder::DecoderHandle::Invalid(); }

void VideoPlayer::Seek(f64 time)
{
    m_clock->Reset(f32(time));
    GetVideos()->GetDecoder()->SeekVideoClip(m_clip, m_clock->GetTime());
    m_consumer->StartSeek();
}

bbool VideoPlayer::IsSeekDone() const { return m_consumer->IsSeekDone(); }

void VideoPlayer::Update(f64 time)
{
    m_clock->Update(f32(time));
    if (IsRemoved())
    {
        GetVideos()->RemovePlayer(StringId(m_info.m_channel), m_consumer);
        DestroyVideoConsumer(m_consumer);
        m_consumer = NULL;
        ResetClip();
    }
}

bbool VideoPlayer::IsAtEnd() const { return m_consumer && m_consumer->IsAtEnd(); }

bbool VideoPlayer::IsStarving() { return GetVideos()->GetDecoder()->IsVideoClipStarving(m_clip); }

VideoConsumer* VideoPlayer::GetConsumer() const { return m_consumer; }

bbool VideoPlayer::HasError() { return GetVideos()->GetDecoder()->GetError(m_clip).m_code != 0; }

videodecoder::DecoderError VideoPlayer::GetError() { return GetVideos()->GetDecoder()->GetError(m_clip); }

videodecoder::Clock* VideoClockCreator::Create() { return new (MemoryId_Video) VideoClockAdapter(m_clock); }

void VideoClockAdapter::Release() { delete this; }

double VideoClockAdapter::GetTime() { return m_clock->GetTime(); }

}  // namespace engine
