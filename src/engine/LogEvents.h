#ifndef ENGINE_LOG_EVENTS_H
#define ENGINE_LOG_EVENTS_H

#include "LogWriter.h"

namespace engine {

extern u64 g_logStartTime;

u64 GetTicks();

template <class T>
inline void WriteValue(Writer& writer, T value)
{
    writer.Write(&value, sizeof(value));
}

// A number written with 7 bits in each byte, the lowest first
struct PackedNumber {
    PackedNumber() {}
    PackedNumber(u32 value) : m_value(value) {}

    void Write(Writer& writer) const;

    u32 m_value;
};

struct LogThread : public PackedNumber {
    LogThread();
    void SetCurrent();
};

struct LogTime {
    LogTime() {}
    LogTime(u64 value) : m_value(value) {}

    void Write(Writer& writer) const;

    u64 m_value;
};

struct LogFlags {
    LogFlags();
    void Write(Writer& writer) const;

    u16 m_value;
};

struct LogString {
    LogString() { m_text[0] = '\0'; }

    void Write(Writer& writer) const;
    void Set(const char* text);

    char m_text[0xFE];
};

enum LogEventType {
    LogEventType_None = 0,
    LogEventType_Allocator = 1,
    LogEventType_Message = 2,
    LogEventType_Module = 14,
    LogEventType_Date = 17,
    LogEventType_Frame = 18
};

class LogEvent {
public:
    LogEvent();
    virtual ~LogEvent() {}
    virtual void Write(Writer& writer) const = 0;

protected:
    void WriteType(Writer& writer) const { WriteValue(writer, m_type); }

    u8 m_type;
    LogFlags m_flags;
    LogTime m_time;
    LogThread m_thread;
};

// A part of the program and where it is in memory
class ModuleEvent : public LogEvent {
public:
    ModuleEvent();
    virtual void Write(Writer& writer) const;

    u32 m_address;
    u32 m_size;
    LogString m_name;
};

class AllocatorEvent : public LogEvent {
public:
    AllocatorEvent() { m_type = LogEventType_Allocator; }
    virtual void Write(Writer& writer) const;

    u8 m_id;
    LogString m_name;
};

class MessageEvent : public LogEvent {
public:
    MessageEvent() { m_type = LogEventType_Message; }
    virtual void Write(Writer& writer) const;

    LogString m_text;
};

class DateEvent : public LogEvent {
public:
    DateEvent() { m_type = LogEventType_Date; }
    virtual void Write(Writer& writer) const;
};

class FrameEvent : public LogEvent {
public:
    FrameEvent() { m_type = LogEventType_Frame; }
    virtual void Write(Writer& writer) const;

    PackedNumber m_frame;
};

// What a log file starts with
class LogHeader {
public:
    static const u8 c_version = 30;

    LogHeader();
    void SetPlatform();
    void Write(Writer& writer) const;

private:
    // The flags that every event in the file has
    struct Flags {
        Flags()
        {
            m_value = 0;
            m_value |= 0x4;
            m_value |= 0x1;
            m_value |= 0x2;
            m_value |= 0x20;
        }
        void Write(Writer& writer) const { WriteValue(writer, m_value); }

        u16 m_value;
    };

    const char* m_magic;
    u8 m_version;
    u8 m_flags;
    u8 m_pointerBits;
    u64 m_time;
    u8 m_unk10;
    u16 m_unk12;
    Flags m_eventFlags;
    u8 m_platform;
    u8 m_unk17;
    u16 m_unk18;
};

}  // namespace engine

#endif  // ENGINE_LOG_EVENTS_H
