#include "Decoder.h"
#include "Clock.h"

#include <algorithm>
#include <math.h>

namespace videodecoder {

inline int ConvertTimeToFrame(double time, double framesPerSecond)
{
    double frame = time * framesPerSecond;
    return (int)(frame > 0.0 ? 0.5 + frame : frame - 0.5);
}

Decoder::Decoder(Clock* clock, InStream* stream, const VideoClipInfo& info)
    : m_clock(clock), m_stream(stream), m_startTime(info.m_startTime), m_duration(info.m_duration), m_clipFrames(0),
      m_state(DecoderState_Closed), m_currentFrame(-1), m_error(0), m_looping(false), m_loopCount(0)
{
    m_videoInfo.m_width = 0;
    m_videoInfo.m_height = 0;
    m_videoInfo.m_frameCount = 0;
    m_videoInfo.m_framesPerSecond = 0.0;
    m_videoInfo.m_sampleRate = 0.0;
    m_videoInfo.m_channels = 0;
    m_videoInfo.m_title = NULL;
}

int Decoder::GetCurrentDisplayFrame()
{
    double time = m_clock->GetTime();
    if (m_looping && m_duration > 0.0 && m_startTime + m_duration < time)
        time = fmod(time - m_startTime, m_duration);
    return TimeToFrame(time);
}

static int Clamp(int value, int low, int high)
{
    return std::min(std::max(value, low), high);
}

int Decoder::TimeToFrame(double time)
{
    return Clamp(ConvertTimeToFrame(time, m_videoInfo.m_framesPerSecond), 0, m_videoInfo.m_frameCount - 1);
}

void Decoder::Fail(int error)
{
    Shutdown();
    m_state = DecoderState_Failed;
    m_error = error;
}

}  // namespace videodecoder
