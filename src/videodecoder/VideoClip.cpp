#include "VideoClip.h"
#include "Clock.h"
#include "Factory.h"
#include "InStream.h"

namespace videodecoder {

static const double NEVER = -1000.0;

static unsigned int s_nextId;

VideoClip::VideoClip(const VideoClipParams& params, const DecoderConfig& config, Factory* factory)
    : m_clock(params.m_clockCreator->Create()), m_stream(params.m_streamCreator->Create()), m_config(config),
      m_decoder(factory->CreateDecoder(params.m_info, &m_config, m_clock, m_stream)), m_consumer(NULL), m_id(s_nextId++),
      m_info(params.m_info), m_lastTime(NEVER), m_streaming(GetHandle(), m_clock, m_stream, m_decoder)
{
}

DecoderHandle VideoClip::GetHandle()
{
    DecoderHandle handle;
    handle.m_clip = this;
    handle.m_id = m_id;
    return handle;
}

















VideoClip::~VideoClip()
{
    m_consumer = NULL;
    Delete(m_decoder, __FILE__, __LINE__);
    m_decoder = NULL;

    if (m_stream)
    {
        m_stream->Release();
        m_stream = NULL;
    }

    if (m_clock)
    {
        m_clock->Release();
        m_clock = NULL;
    }
}

bool VideoClip::IsOpen()
{
    return m_decoder->IsOpen();
}

void VideoClip::GetError(DecoderError& error)
{
    error = DecoderError();
    if (m_stream)
        m_stream->GetError(error);
    if (error.m_code == 0 && m_decoder->GetError() == 1)
        error = DecoderError(DecoderError::Code_NoStream);
}

inline bool StartsAtOnce(unsigned int flags) { return !(flags & VideoClipFlag_StartLater); }

inline bool IsStarted(double startTime, double time, double preloadTime) { return startTime - preloadTime <= time; }

inline bool IsFinished(double startTime, double duration, double time)
{
    return duration > 0.0 ? startTime + duration <= time : false;
}

inline bool ClosesAtEnd(unsigned int flags) { return (flags & VideoClipFlag_CloseAtEnd) != 0; }

void VideoClip::Update(CommandList& commands)
{
    double time = m_clock->GetTime();
    DecoderHandle handle = GetHandle();
    double preloadTime = m_decoder->GetPreloadTime();

    bool wasStarted = NEVER == m_lastTime ? false : StartsAtOnce(m_info.m_flags) || IsStarted(m_info.m_startTime, m_lastTime, preloadTime);
    bool started = StartsAtOnce(m_info.m_flags) || IsStarted(m_info.m_startTime, time, preloadTime);
    if (!wasStarted && started)
    {
        {
            DecoderCommand command(DecoderCommand_Open, handle, time);
            commands.push_back(command);
        }
        if (m_info.m_startTime > m_decoder->Unk44())
            {
                DecoderCommand command(DecoderCommand_Seek, handle, time, m_info.m_startTime);
                commands.push_back(command);
            }
        if (m_info.m_duration > 0.0)
            {
                DecoderCommand command(DecoderCommand_SetEndTime, handle, time, m_info.m_startTime + m_info.m_duration);
                commands.push_back(command);
            }
        {
            DecoderCommand command(DecoderCommand_Resume, handle, time);
            commands.push_back(command);
        }
    }

    bool wasFinished = NEVER == m_lastTime ? false : IsFinished(m_info.m_startTime, m_info.m_duration, m_lastTime);
    bool finished = IsFinished(m_info.m_startTime, m_info.m_duration, time);
    if (!wasFinished && finished && ClosesAtEnd(m_info.m_flags))
        {
            DecoderCommand command(DecoderCommand_Shutdown, handle, time);
            commands.push_back(command);
        }

    m_lastTime = time;
    m_streaming.Update(commands);
}

void VideoClip::Cancel()
{
    if (m_stream)
        m_stream->Unk34();
}

}  // namespace videodecoder
