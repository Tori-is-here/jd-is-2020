#include "VideoPlayer.h"

#include "Engine.h"

namespace engine {

GameVideoClock::GameVideoClock() : m_startTime(0.0), m_pauseTime(0.0), m_stopTime(0.0), m_pausedDuration(0.0) {}

void GameVideoClock::Start()
{
    m_startTime = g_engine.m_time;
    m_pauseTime = 0.0;
    m_pausedDuration = 0.0;
    m_stopTime = 0.0;
}

void GameVideoClock::Stop()
{
    m_stopTime = g_engine.m_time;
    m_pauseTime = 0.0;
}

void GameVideoClock::Pause()
{
    if (0.0 == m_pauseTime)
        m_pauseTime = g_engine.m_time;
}

void GameVideoClock::Resume()
{
    if (0.0 != m_pauseTime)
    {
        f64 now = g_engine.m_time;
        m_pausedDuration += now - m_pauseTime;
        m_pauseTime = 0.0;
    }
}

f64 GameVideoClock::GetTime() const
{
    f64 now;
    if (IsRunning())
        now = g_engine.m_time;
    else if (0.0 != m_stopTime)
        now = m_stopTime;
    else
        now = m_pauseTime;
    if (0.0 == m_startTime)
        return m_startTime;
    return now - m_startTime - m_pausedDuration;
}

void GameVideoClock::Reset(Beat beat)
{
    m_startTime = 0.0;
    m_pauseTime = 0.0;
    m_stopTime = 0.0;
    m_pausedDuration = 0.0;
}

}  // namespace engine
