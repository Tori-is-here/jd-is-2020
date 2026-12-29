#include "GameLog.h"
#include "Engine.h"
#include "LogEvents.h"

namespace engine {

String8 GetPlatformName(const u32& platform);

class BufferedFile : public BufferedWriter {
public:
    BufferedFile() { m_writer = &m_file; }
    virtual ~BufferedFile() { Close(); }

private:
    FileWriter m_file;
};

class CompressedBufferedFile : public BufferedWriter {
public:
    CompressedBufferedFile() { m_writer = &m_file; }
    virtual ~CompressedBufferedFile() { Close(); }

private:
    CompressedFileWriter m_file;
};

template <class T>
void DeleteObject(T* p)
{
    if (p) {
        p->~T();
        Free(p);
    }
}

class LogLock {
public:
    LogLock(OSMutex& mutex) : m_mutex(mutex) { OSLockMutex(&m_mutex); }
    ~LogLock() { OSUnlockMutex(&m_mutex); }

private:
    OSMutex& m_mutex;
};

// Not in the program, but its strings are
void TestGameLog(GameLog& log, u32 count)
{
    AllocatorEvent allocator;
    allocator.m_name.Set("MyFakeAllocator");
    MessageEvent message;
    message.m_text.Set("MyFakeContextTag");
    for (u32 i = 0; i < count; ++i) {
        String8 text;
        text.SetFormat("Loop => %d", i);
        log.WriteMessage(text.CStr());
    }
}

static void WriteModule(const char* name, u32 address, u32 size, Writer& writer)
{
    ModuleEvent event;
    event.m_address = address;
    event.m_size = size;
    event.m_name.Set(name);
    event.Write(writer);
}

inline GameLog::GameLog()
{
    OSInitMutex(&m_mutex);
    m_open = false;
    m_writer = NULL;
    FillMemory(m_buffer, 0, sizeof(m_buffer));
    m_paused = 0;
    m_thread = c_noThread;
}

GameLog::~GameLog()
{
    if (m_writer)
        DeleteObject(m_writer);
}

String8 GameLog::GetDefaultName() const
{
    String8 name;
    const char* game = "JD2020";
    SystemTime time;
    GetSystem()->GetTime(time);
    u32 platformId = 5;
    String8 platform = GetPlatformName(platformId);
    name.SetFormat("%s_%02d-%s-%d_%02dh%02d_%s_v%d.gml", game, time.m_day, time.GetMonthName(), time.m_year, time.m_hour,
                   time.m_minute, platform.CStr(), LogHeader::c_version);
    return name;
}

void GameLog::Open(const char* name)
{
    m_path = Path(name, 0);
    m_path.SetWritable();
    bbool compressed = m_path.GetExtension().Equals("gmlz");
    if (compressed)
        m_writer = new (Allocate(sizeof(CompressedBufferedFile), MemoryId_GameLog)) CompressedBufferedFile();
    else
        m_writer = new (Allocate(sizeof(BufferedFile), MemoryId_GameLog)) BufferedFile();
    if (m_writer->Open(m_path)) {
        LogHeader header;
        header.Write(*m_writer);
        WriteDate();
        WriteAllocator();
        WriteModules();
        m_open = true;
    }
}

void GameLog::WriteDate()
{
    MemoryWriter writer(m_buffer, c_eventSize);
    DateEvent event;
    event.Write(writer);
    m_writer->Write(writer.GetData(), writer.GetSize());
}

void GameLog::WriteAllocator()
{
    LogLock lock(m_mutex);
    const char* name = "Unknown allocator";
    MemoryWriter writer(m_buffer, c_eventSize);
    AllocatorEvent event;
    event.m_id = 1;
    event.m_name.Set(name);
    event.Write(writer);
    m_writer->Write(writer.GetData(), writer.GetSize());
}

void GameLog::WriteModules()
{
    LogLock lock(m_mutex);
    GetSystem()->ForEachModule(WriteModule, *m_writer);
}

void GameLog::WriteMessage(const char* text)
{
    if (IsLogging()) {
        LogLock lock(m_mutex);
        MemoryWriter writer(m_buffer, c_eventSize);
        MessageEvent event;
        event.m_text.Set(text);
        event.Write(writer);
        if (m_writer)
            m_writer->Write(writer.GetData(), writer.GetSize());
        }
}

void GameLog::SetFrame(u32 frame)
{
    if (IsLogging()) {
        LogLock lock(m_mutex);
        MemoryWriter writer(m_buffer, c_eventSize);
        FrameEvent event;
        event.m_frame.m_value = frame;
        event.Write(writer);
        if (m_writer)
            m_writer->Write(writer.GetData(), writer.GetSize());
        }
}

GameLog* GameLog::Get()
{
    static GameLog s_log;
    return &s_log;
}

}  // namespace engine
