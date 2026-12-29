#include "LogEvents.h"
#include "Engine.h"
#include "Thread.h"

#include <string.h>

namespace engine {

u64 g_logStartTime;

LogEvent::LogEvent()
{
    if (GetSystem())
        m_time.m_value = GetTicks() - g_logStartTime;
    else
        m_time.m_value = 0;
    m_type = LogEventType_None;
}

ModuleEvent::ModuleEvent()
{
    m_type = LogEventType_Module;
    m_address = 0;
    m_size = 0;
}

void ModuleEvent::Write(Writer& writer) const
{
    WriteType(writer);
    WriteValue(writer, m_address);
    WriteValue(writer, m_size);
    m_name.Write(writer);
}

void AllocatorEvent::Write(Writer& writer) const
{
    WriteType(writer);
    m_flags.Write(writer);
    m_time.Write(writer);
    m_thread.Write(writer);
    WriteValue(writer, m_id);
    m_name.Write(writer);
}

void MessageEvent::Write(Writer& writer) const
{
    WriteType(writer);
    m_text.Write(writer);
}

// A date, before it is put together
struct DateParts {
    DateParts() : m_high(0), m_low(0) {}

    u32 m_high;
    u32 m_low;
};

void DateEvent::Write(Writer& writer) const
{
    DateParts date;
    if (GetSystem())
        GetSystem()->GetDate(reinterpret_cast<u64&>(date));
    WriteType(writer);
    LogTime(reinterpret_cast<u64&>(date)).Write(writer);
}

void FrameEvent::Write(Writer& writer) const
{
    WriteType(writer);
    m_time.Write(writer);
    m_frame.Write(writer);
}

LogFlags::LogFlags()
{
    m_value = 0;
    m_value |= 0x1;
    m_value |= 0x4;
    m_value |= 0x2;
    m_value |= 0x20;
    m_value |= 0x2000;
}

void LogFlags::Write(Writer& writer) const { WriteValue(writer, m_value); }

void LogString::Write(Writer& writer) const
{
    u8 length = strlen(m_text);
    WriteValue(writer, length);
    writer.Write(m_text, length);
}

void LogString::Set(const char* text)
{
    strncpy(m_text, text, sizeof(m_text) - 1);
    m_text[sizeof(m_text) - 1] = '\0';
}

void LogTime::Write(Writer& writer) const
{
    WriteValue(writer, static_cast<u32>(m_value & 0xFFFFFFFF));
    PackedNumber(static_cast<u32>(m_value >> 32)).Write(writer);
}

void PackedNumber::Write(Writer& writer) const
{
    u32 value = m_value;
    do {
        u8 part = value & 0x7F;
        if (value >= 0x80) {
            part |= 0x80;
            value >>= 7;
        } else {
            value = 0;
        }
        WriteValue(writer, part);
    } while (value != 0);
}

LogThread::LogThread() { SetCurrent(); }

void LogThread::SetCurrent() { m_value = GetCurrentThread(); }

u64 GetTicks()
{
    u64 ticks;
    GetSystem()->GetTicks(ticks);
    return ticks;
}

}  // namespace engine
