#include "Decoder_WebM.h"
#include "ClientProfiler.h"
#include "InStream.h"
#include "Log.h"
#include "Thread.h"

#include <algorithm>
#include <string.h>
#include <vector>

namespace videodecoder {

static unsigned int s_maxCores = 8;
static unsigned int s_maxThreads = 7;

static void MakeCodecConfig(vpx_codec_dec_cfg_t& result, const DecoderConfig* config)
{
    memset(&result, 0, sizeof(result));
    result.threads = 1;
    if (config)
    {
        result.threads = config->m_threading.m_threads + 1;
        unsigned int count = std::min(config->m_threading.m_threads, std::min(s_maxCores, s_maxThreads));
        for (unsigned int i = 0; i < count; ++i)
            result.reserved[i] = config->m_threading.m_cores[i];
    }


}

Decoder_WebM::Decoder_WebM(Clock* clock, InStream* stream, const VideoClipInfo& info, const DecoderConfig* config)
    : Decoder(clock, stream, info), m_consumer(NULL), m_bound(false), m_unk260(2.0), m_unk268(2.0), m_endFrame(-1),
      m_seekTargetFrame(-1), m_pauseCount(1), m_config(config)
{
}



































void Decoder_WebM::Open()
{
    if (m_state == DecoderState_Closed || m_state == DecoderState_Failed)
    {
        m_state = DecoderState_Closed;
        m_error = 0;

        vpx_codec_dec_cfg_t config;
        MakeCodecConfig(config, m_config);
        bool ready = m_video.Init(&config) && InitParser();
        if (m_parser.HasAudio())
        {
            size_t size = 0;
            const unsigned char* header = m_parser.GetAudioHeader(size);
            ready = ready && m_audio.Init(header, size);
        }

        bool opened = ready && RetrieveVideoInfo();
        if (opened && m_consumer)
        {
            ImageFormat imageFormat = g_noImageFormat;
            GetImageFormat(imageFormat);
            AudioFormat audioFormat = g_noAudioFormat;
            GetAudioFormat(audioFormat);
            PlaybackRange range;
            GetPlaybackRange(range);
            m_bound = m_consumer->BindConsumer(imageFormat, 5, audioFormat, this, m_clock, range);
        }

        if (!opened)
            Fail(1);
        else
            m_state = DecoderState_Paused;
    }
    else
        DECODER_INFO(LogLevel_Medium, "DecoderWebM::Open() on already opened video! Ignoring.");
}

void Decoder_WebM::Seek(double time)
{
    DoSeek(time, true);
}



void Decoder_WebM::Resume()
{
    --m_pauseCount;
    if (m_state == DecoderState_Paused && m_pauseCount <= 0)
    {
        m_state = DecoderState_Playing;
        m_parser.Resume();
    }
    else if (m_state != DecoderState_Paused && m_state != DecoderState_Playing)
        DECODER_INFO(LogLevel_Low, "DecoderWebM::Resume() called when decoder in in incompatible state (%i)", m_state);
}



void Decoder_WebM::Pause()
{
    ++m_pauseCount;
    if (m_state == DecoderState_Playing && m_pauseCount > 0)
    {
        m_state = DecoderState_Paused;
        m_parser.Pause();
    }
    else if (m_state != DecoderState_Paused && m_state != DecoderState_Playing)
        DECODER_INFO(LogLevel_Low, "DecoderWebM::Pause() called when decoder in in incompatible state (%i)", m_state);
}

void Decoder_WebM::Shutdown()
{
    RemoveConsumer();
    m_parser.ShutdownAudio();
    m_parser.ShutdownVideo();
    m_audio.Shutdown();
    m_parser.Shutdown();
    m_video.Shutdown();
    m_state = DecoderState_Closed;
}

void Decoder_WebM::SetEndTime(double time)
{
    m_endFrame = TimeToFrame(time);
}

void Decoder_WebM::SetConsumer(Consumer* consumer)
{
    if (m_bound)
        RemoveConsumer();
    m_consumer = consumer;
    if (m_state != DecoderState_Closed)
    {
        ImageFormat imageFormat = g_noImageFormat;
        GetImageFormat(imageFormat);
        AudioFormat audioFormat = g_noAudioFormat;
        GetAudioFormat(audioFormat);
        PlaybackRange range;
        GetPlaybackRange(range);
        m_bound = m_consumer->BindConsumer(imageFormat, 5, audioFormat, this, m_clock, range);
    }
}

void Decoder_WebM::RemoveConsumer()
{
    if (m_consumer && m_bound)
    {
        while (!m_consumer->UnbindConsumer())
            SleepThread(5);
        m_bound = false;
    }
    m_consumer = NULL;
}

void Decoder_WebM::Query(int what, const void* arg)
{
    if (m_consumer)
    {
        switch (what)
        {
        case 1:
            m_consumer->Query(what, arg);
            break;
        case 2:
            if (m_state != DecoderState_Closed)
                arg = m_videoInfo.m_title ? m_videoInfo.m_title : m_stream->GetName();
            m_consumer->Query(what, arg);
            break;
        }
    }
}

bool Decoder_WebM::CanDecode()
{
    if (m_parser.GetTrack() == TrackType_Video)
        return CanConsumeVideo();
    else if (m_parser.GetTrack() == TrackType_Audio)
        return CanConsumeAudio();
    return m_consumer && m_consumer->IsBoundTo(this);
}







































void Decoder_WebM::Decode()
{
    if (m_state == DecoderState_Playing)
    {
        switch (m_parser.GetTrack())
        {
        case TrackType_Video:
            if (DecodeVideoFrame(m_parser.GetTime()))
            {
                ScopedProfiler profiler(m_consumer, ProfilerEvent_Parse);
                if (m_looping && IsLastFrame(m_currentFrame))
                {
                    ++m_loopCount;
                    DoSeek(m_startTime, false);
                }
                else
                    m_parser.AdvanceToNextFrame();
            }
            break;
        case TrackType_Audio:
            if (DecodeAudioPacket(m_parser.GetTime(), true))
            {
                ScopedProfiler profiler(m_consumer, ProfilerEvent_Parse);
                m_parser.AdvanceToNextFrame();
            }
            break;
        case TrackType_None:
        {
            ScopedProfiler profiler(m_consumer, ProfilerEvent_Parse);
            bool parsed = true;
            if (!m_parser.IsEndOfStream())
                parsed = m_parser.AdvanceToNextFrame();
            if (m_parser.GetTrack() == TrackType_None && parsed)
                Pause();
            else if (!parsed)
                SleepThread(2);
            break;
        }
        }
    }
    else
        DECODER_INFO(LogLevel_Low, "DecoderWebM::Decode() called when decoder in in incompatible state (%i)", m_state);
}

void Decoder_WebM::Update()
{
    m_parser.Update();
}

bool Decoder_WebM::InitParser()
{
    bool ready = m_parser.Init(m_stream, m_config);
    ready = ready && m_parser.InitVideo(this);
    ready = ready && m_parser.InitAudio(this);
    return ready;
}








bool Decoder_WebM::RetrieveVideoInfo()
{
    const WebMInfo& info = m_parser.GetInfo();
    m_videoInfo.m_width = info.m_width;
    m_videoInfo.m_height = info.m_height;
    m_videoInfo.m_frameCount = (int)(info.m_duration * info.m_framesPerSecond);
    m_videoInfo.m_framesPerSecond = info.m_framesPerSecond;
    m_videoInfo.m_sampleRate = info.m_sampleRate;
    m_videoInfo.m_channels = info.m_channels;
    m_videoInfo.m_title = info.m_title;

    if (m_startTime < 0.0)
    {
        DECODER_LOG(LogLevel_Medium, "Bad video clip's (%s) start value: %.02fs. Clamping to 0.0s!", m_stream->GetName(), m_startTime);
        m_startTime = 0.0;
    }


    if (m_duration < 0.0)
    {
        DECODER_LOG(LogLevel_Medium, "Bad video clip's (%s) duration value: %.02fs. Clamping to 0.0s!", m_stream->GetName(), m_duration);
        m_duration = 0.0;
    }

    if (m_duration == 0.0)
        m_duration = info.m_duration;




    if (m_startTime + m_duration > info.m_duration)
    {
        DECODER_LOG(LogLevel_Medium, "Bad video clip (%s) end: set %.02fs but video is %.02fs long", m_stream->GetName(), m_startTime + m_duration, info.m_duration);
        m_duration = info.m_duration - m_startTime;
    }

    int first = TimeToFrame(m_startTime);
    m_clipFrames = TimeToFrame(m_startTime + m_duration) - first + 1;
    return true;
}

bool Decoder_WebM::IsLastFrame(int frame) const
{
    return frame != -1 && (frame == m_videoInfo.m_frameCount - 1 || (m_endFrame != -1 && frame >= m_endFrame));
}

bool Decoder_WebM::CanConsumeVideo()
{
    return m_consumer && m_consumer->IsBoundTo(this) && !m_consumer->IsFreeVideoEmpty() && !m_consumer->IsVideoFull();
}















bool Decoder_WebM::DecodeVideoFrame(double time)
{
    bool done = false;
    int current = GetCurrentDisplayFrame();
    int frame = TimeToFrame(time);
    int position = frame + GetLoopFrames();

    if (CanConsumeVideo() || position < current)
    {
        bool skipped = false;
        if (position + 5 < current && m_parser.CanSeek() && m_seekTargetFrame == -1)
        {
            DECODER_WARN(LogLevel_Low, "Catching up: frameToDecode: %d, currentDisplayFrame: %d", position, current);
            skipped = SkipToKeyframe(5);
            if (skipped)
                m_audio.OnSeek();
        }











        if (!skipped || m_currentFrame == -1)
        {
            bool show = frame == m_seekTargetFrame || position >= current || m_currentFrame == -1;
            DecodeResult result = DecodeAndShowFrame(time, frame, show);
            if (result != DecodeResult_DecodeFailed)
            {
                if (frame >= m_seekTargetFrame && m_seekTargetFrame != -1 && result == DecodeResult_Shown)
                {
                    DECODER_INFO(LogLevel_Low, "Finishing seeking: frameToDecode: %d, m_seekTargetFrame: %d", frame, m_seekTargetFrame);
                    m_seekTargetFrame = -1;
                }

                if (IsLastFrame(frame))
                    Pause();
                done = true;
            }
        }
    }
    return done;
}

bool Decoder_WebM::CanConsumeAudio()
{
    return m_consumer && m_consumer->IsBoundTo(this) &&
           !(m_consumer->WantsAudio() && (m_consumer->IsFreeAudioEmpty() || m_consumer->IsAudioFull()));
}

bool Decoder_WebM::DecodeAudioPacket(double time, bool decode)
{
    bool done = false;
    if (CanConsumeAudio())
    {
        if (m_consumer->WantsAudio() && decode)
        {
            const unsigned char* data = NULL;
            unsigned int size = 0;
            bool decoded = false;
            int packet = m_audio.GetPacketCount();
            done = m_parser.AcquireFrame(TrackType_Audio, packet, &data, &size);
            if (done)
            {
                ScopedProfiler profiler(m_consumer, ProfilerEvent_DecodeAudio);
                decoded = m_audio.Decode(data, size);
            }
            if (decoded)
            {
                ScopedProfiler profiler(m_consumer, ProfilerEvent_CopyAudio);
                CopyFrameToAudioPacket(time);
            }
            if (done)
                m_parser.DiscardFrame(TrackType_Audio, packet);
            done = done && decoded;
        }
        else
        {
            const unsigned char* data = NULL;
            unsigned int size = 0;
            if (m_parser.AcquireFrame(TrackType_Audio, 0, &data, &size))
                m_parser.DiscardFrame(TrackType_Audio, 0);
            done = true;
        }
    }
    return done;
}

Decoder_WebM::DecodeResult Decoder_WebM::DecodeAndShowFrame(double time, int frame, bool show)
{
    const unsigned char* data = NULL;
    unsigned int size = 0;
    bool acquired = m_parser.AcquireFrame(TrackType_Video, frame, &data, &size);
    DecodeResult result = DecodeResult_DecodeFailed;
    if (acquired)
    {
        ScopedProfiler profiler(m_consumer, ProfilerEvent_DecodeVideo);
        if (m_video.Decode(data, size))
            result = DecodeResult_Shown;
    }

    if (result == DecodeResult_Shown)
    {
        m_currentFrame = frame;
        if (show)
        {
            ScopedProfiler profiler(m_consumer, ProfilerEvent_CopyVideo);
            if (!CopyFrameToImage(time, frame))
                result = DecodeResult_CopyFailed;
        }
    }

    if (acquired)
        m_parser.DiscardFrame(TrackType_Video, frame);

    ClientProfiler* profiler = m_consumer->GetProfiler();
    if (profiler)
        profiler->SetValue(ProfilerEvent_Stream, m_parser.GetBufferedPercent());
    return result;
}

bool Decoder_WebM::SkipToKeyframe(int step)
{
    int target = GetCurrentDisplayFrame();
    int found = 0;
    int last = m_videoInfo.m_frameCount - 1;
    int current;
    bool ok;
    do
    {
        target += step;
        target = std::min(target, last);
        ok = m_parser.SeekRequest(target, &found, true);
        current = GetCurrentDisplayFrame();
    } while (ok && found <= current);
    return ok;
}

































void Decoder_WebM::DoSeek(double time, bool notify)
{
    if (m_state != DecoderState_Closed && m_state != DecoderState_Failed)
    {
        if (!m_parser.CanSeek())
            DECODER_WARN(LogLevel_Low, "Seeking is not allowed.");

        if (m_parser.CanSeek())
        {
            if (time < m_startTime || time > m_startTime + m_duration)
            {






                DECODER_WARN(LogLevel_Medium, "Video %s Seek to frame time %.02fs, out of clip bounds [%.02fs; %.02fs]", m_stream->GetName(), time, m_startTime, m_startTime + m_duration);
            }


            m_seekTargetFrame = TimeToFrame(time);
            DECODER_INFO(LogLevel_Low, "DecoderWebM seeking to %d", m_seekTargetFrame);

            int found = 0;
            if (m_parser.SeekRequest(m_seekTargetFrame, &found, false))
            {
                if (notify)
                    m_consumer->Seek(m_seekTargetFrame);
                m_audio.OnSeek();
                if (m_seekTargetFrame - found != 0)
                {







                    DECODER_WARN(LogLevel_Medium, "Video %s Seek to frame %d (%.02fs) but found keyframe at %d", m_stream->GetName(), m_seekTargetFrame, m_seekTargetFrame / m_parser.GetInfo().m_framesPerSecond, found);
                }
                if (IsLastFrame(m_currentFrame))
                    Resume();
            }
            else
            {


                DECODER_WARN(LogLevel_Low, "DecoderWebM error when seeking to %d", m_seekTargetFrame);
                m_seekTargetFrame = -1;
                if (notify)
                    m_consumer->Seek(-1);
            }
        }
    }
}

void VideoFrame::Clear()
{
    memset(this, 0, sizeof(*this));
}

void AudioFrame::Clear()
{
    memset(this, 0, sizeof(*this));
}









bool Decoder_WebM::CopyFrameToImage(double time, int frame)
{
    bool copied = false;
    DECODER_ASSERT(CanConsumeVideo(), "CopyFrameToImage() called when consumer is not ready to receive new image!");

    VideoFrame decoded;
    decoded.Clear();
    if (m_video.GetFrame(&decoded))
    {
        if (decoded.m_format.m_planes[0].m_width != m_videoInfo.m_width)
        {

            DECODER_WARN(LogLevel_Low, "The output video width is different to what we're expecting (exp: %i found: %i).", m_videoInfo.m_width, decoded.m_format.m_planes[0].m_width);
            return false;
        }


        if (decoded.m_format.m_planes[0].m_height != m_videoInfo.m_height)
        {
            DECODER_WARN(LogLevel_Low, "The output video height is different to what we're expecting (exp: %i found: %i).", m_videoInfo.m_height, decoded.m_format.m_planes[0].m_height);
            return false;
        }



        VideoFrame image = m_consumer->PopFreeVideo();
        m_consumer->CopyImage(decoded, image);
        image.m_time = time + GetLoopTime();
        image.m_index = frame;
        m_consumer->PushVideo(image);
        copied = true;
    }
    else
        DECODER_WARN(LogLevel_Low, "DecoderWebM::CopyFrameToImage(): Failed to get the frame (%d) from the decoder!", frame);
    return copied;
}




void Decoder_WebM::CopyFrameToAudioPacket(double time)
{
    DECODER_ASSERT(CanConsumeAudio(), "CopyFrameToAudioPacket() called when consumer is not ready to receive new audio packet!");

    AudioFrame decoded;
    decoded.Clear();
    m_audio.GetFrame(&decoded);
    if (decoded.m_samples && decoded.m_sampleCount > 0)
    {
        AudioFrame packet = m_consumer->PopFreeAudio();
        decoded.m_sampleCount = m_consumer->CopyAudio(decoded, packet);
        packet.m_time = time + GetLoopTime();
        m_consumer->PushAudio(packet);
        m_audio.ReleaseFrame(&decoded);
    }
}

void Decoder_WebM::GetImageFormat(ImageFormat& format)
{
    unsigned short stride = (m_videoInfo.m_width + 31) & ~31;

    format.m_planes[0].m_width = m_videoInfo.m_width;
    format.m_planes[0].m_height = m_videoInfo.m_height;
    format.m_planes[0].m_stride = stride + 64;

    format.m_planes[1].m_width = m_videoInfo.m_width >> 1;
    format.m_planes[1].m_height = m_videoInfo.m_height >> 1;
    format.m_planes[1].m_stride = (stride >> 1) + 32;

    format.m_planes[2].m_width = m_videoInfo.m_width >> 1;
    format.m_planes[2].m_height = m_videoInfo.m_height >> 1;
    format.m_planes[2].m_stride = (stride >> 1) + 32;
}

void Decoder_WebM::GetAudioFormat(AudioFormat& format)
{
    if (m_parser.HasAudio())
    {
        format.m_present = 1;
        format.m_channels = m_videoInfo.m_channels;
        format.m_sampleRate = (unsigned int)m_videoInfo.m_sampleRate;
    }
}

void Decoder_WebM::GetPlaybackRange(PlaybackRange& range)
{
    range.m_start = m_startTime;
    range.m_duration = m_duration;
    range.m_framesPerSecond = m_videoInfo.m_framesPerSecond;
    range.m_looping = m_looping;
}

}  // namespace videodecoder
