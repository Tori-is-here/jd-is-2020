#include "LogEvents.h"

namespace engine {

LogHeader::LogHeader()
{
    m_magic = "MEMORYLOGGERFILE";
    m_version = c_version;
    m_flags = 0;
    m_flags |= 0x1;
    m_flags |= 0x4;
    m_flags |= 0x8;
    m_flags |= 0x20;
    m_pointerBits = 32;
    m_time = GetTicks();
    g_logStartTime = m_time;
    m_unk10 = 0;
    m_unk12 = 0;
    SetPlatform();
    m_unk17 = 0;
    m_unk18 = 0;
}

void LogHeader::SetPlatform() { m_platform = 9; }

void LogHeader::Write(Writer& writer) const
{
    writer.Write(m_magic, 16);
    WriteValue(writer, m_version);
    WriteValue(writer, m_flags);
    WriteValue(writer, m_pointerBits);
    WriteValue(writer, m_time);
    WriteValue(writer, m_unk10);
    WriteValue(writer, m_unk12);
    m_eventFlags.Write(writer);
    WriteValue(writer, m_platform);
    WriteValue(writer, m_unk17);
    WriteValue(writer, m_unk18);
}

}  // namespace engine
