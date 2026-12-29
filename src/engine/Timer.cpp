#include "Timer.h"

#include "Archive.h"
#include "SystemAdapter.h"

namespace engine {

static inline f64 GetTime() { return Singleton<SystemAdapter>::s_instance->GetSeconds(); }

Timer::Timer() { Reset(); }

Timer::Timer(const Timer& x)
{
    Reset();
    m_total = x.m_total;
}

void Timer::Reset()
{
    m_total = 0.0;
    Clear();
}

void Timer::Clear()
{
    m_start = 0.0;
    m_running = 0;
}

void Timer::Start()
{
    if (!m_running)
    {
        m_start = GetTime();
        m_running = 1;
    }
}

void Timer::Stop()
{
    if (m_running)
    {
        m_total += GetTime() - m_start;
        m_running = 0;
    }
}

f64 Timer::GetSeconds() const
{
    if (m_running)
        return m_total + GetTime() - m_start;
    return m_total;
}

f64 Timer::GetMinutes() const { return GetSeconds() / 60.0; }

f64 Timer::GetMilliseconds() const { return 1000.0 * GetSeconds(); }

void Timer::Serialize(Archive& archive)
{
    if (!archive.IsReading() && m_running)
    {
        Stop();
        Start();
    }
    archive.SerializeBytes(m_total);
}

Timer& Timer::operator=(const Timer& x)
{
    m_total = x.GetSeconds();
    m_running = 0;
    return *this;
}

}  // namespace engine
