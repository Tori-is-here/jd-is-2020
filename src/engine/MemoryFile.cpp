#include "MemoryFile.h"

namespace engine {

volatile u64 MemoryFile::s_time;

MemoryFile::MemoryFile(u64 capacity)
    : m_capacity(capacity), m_size(0), m_position(0), m_time(0), m_owned(true), m_canRead(false), m_canWrite(false),
      m_open(false)
{
    m_mutex.Init();
    m_data = new u8[capacity];
}

MemoryFile::~MemoryFile()
{
    if (m_owned) {
        delete[] m_data;
        m_data = NULL;
    }
    m_mutex.Shutdown();
}

bbool MemoryFile::Open(const Path& path, u32 mode, u32 unk)
{
    ScopedLock lock(m_mutex);
    if (!m_open && m_data) {
        if (mode & FileMode_Create)
            m_size = 0;
        m_position = 0;
        m_canRead = (mode & FileMode_Read) != 0;
        m_canWrite = (mode & FileMode_Write) != 0;
        m_open = true;
        return 1;
    }
    return 0;
}

void MemoryFile::Close() { m_open = false; }

bbool MemoryFile::Read(void* data, u32 size)
{
    u32 done = 0;
    return Read(data, size, &done) && done == size;
}

bbool MemoryFile::Read(void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = 0;
    u32 count = 0;
    if (m_open && m_canRead) {
        u64 length = Min<u64>(m_size - m_position, size);
        count = length;
        if (length) {
            CopyMemory(data, m_data + m_position, length);
            m_position += length;
        }
        result = 1;
    }
    if (done)
        *done = count;
    return result;
}

bbool MemoryFile::Write(const void* data, u32 size)
{
    u32 done = 0;
    return Write(data, size, &done) && done == size;
}

bbool MemoryFile::Write(const void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = 0;
    u32 count = 0;
    if (m_open && m_owned && m_canWrite) {
        u64 length = Min<u64>(m_capacity - m_position, size);
        count = length;
        if (length) {
            CopyMemory(m_data + m_position, data, length);
            m_position += length;
        }
        m_size = Max(m_size, m_position);
        m_time = s_time++;
        result = 1;
    }
    if (done)
        *done = count;
    return result;
}

u64 MemoryFile::Seek(u64 offset, u16 origin)
{
    ScopedLock lock(m_mutex);
    if (m_open) {
        u64 end = m_canWrite ? m_capacity : m_size;
        switch (origin) {
        case SeekOrigin_Begin:
            m_position = Max<u64>(0, Min(offset, end));
            break;
        case SeekOrigin_Current:
            m_position = Max<u64>(0, Min(m_position + offset, end));
            break;
        case SeekOrigin_End:
            // The game adds to the position here too
            m_position = Max<u64>(0, Min(m_position + offset, end));
            break;
        }
    }
    return m_position;
}

u64 MemoryFile::GetSize() { return m_size; }

u64 MemoryFile::GetTime() { return m_time; }

}  // namespace engine
