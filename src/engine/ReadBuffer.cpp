#include "WiiFile.h"

namespace engine {

ReadBuffer::ReadBuffer(u32 size, u32 fileSize, BufferSource* source)
    : m_size(size), m_data(static_cast<u8*>(AllocateAligned(size, 0x20, MemoryId_ReadBuffer, 0))), m_start(0), m_count(0),
      m_available(0), m_position(0), m_fileSize(fileSize), m_source(source)
{
    FillMemory(m_data, 0, m_size);
}

ReadBuffer::~ReadBuffer()
{
    FreeAligned(m_data);
    m_data = NULL;
}

u32 ReadBuffer::Read(void* to, u32 size)
{
    u32 count = Min(size, m_available);
    if (count)
    {
        CopyMemory(to, m_data + m_size - m_available, count);
        m_available -= count;
        m_position += count;
    }
    return count;
}

u64 ReadBuffer::Seek(u64 offset, u16 origin)
{
    u32 old = m_position;
    switch (origin)
    {
    case SeekOrigin_Current:
        m_position += offset;
        break;
    case SeekOrigin_Begin:
        m_position = offset;
        break;
    case SeekOrigin_End:
        m_position = m_fileSize - static_cast<u32>(offset);
        break;
    }
    if (m_position != old)
        UpdateAvailable();
    return m_position;
}

u32 ReadBuffer::Fill(u32 start, u32 count)
{
    u8* to = m_data + m_size - count;
    m_start = start;
    m_count = count;
    UpdateAvailable();
    return m_source->ReadAt(to, start, count);
}

void ReadBuffer::UpdateAvailable()
{
    if (m_position >= m_start && m_position < m_start + m_count)
        m_available = m_count - (m_position - m_start);
    else
        m_available = 0;
}

}  // namespace engine
