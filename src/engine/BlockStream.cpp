#include "BlockStream.h"

namespace engine {

volatile u64 BlockStream::s_time;

BlockStream::BlockStream(u64 capacity)
    : m_capacity(capacity), m_size(0), m_position(0), m_blockSize(Min<u32>(0x8000, capacity)), m_time(0), m_owned(true),
      m_canRead(false), m_canWrite(false), m_open(false)
{
    m_mutex.Init();
}

BlockStream::BlockStream(const BlockStream& x)
    : m_blocks(x.m_blocks), m_capacity(x.m_capacity), m_size(x.m_size), m_position(0), m_blockSize(x.m_blockSize),
      m_time(x.m_time), m_owned(false), m_canRead(false), m_canWrite(false), m_open(false)
{
    m_mutex.Init();
}

BlockStream::~BlockStream()
{
    if (m_owned)
        FreeBlocks();
    m_mutex.Shutdown();
}

bbool BlockStream::Open(const Path& path, u32 mode)
{
    ScopedLock lock(m_mutex);
    if (!m_open) {
        if ((mode & FileMode_Write) && !m_owned)
            return 0;
        if (mode & FileMode_Create) {
            FreeBlocks();
            m_size = 0;
        }
        m_position = 0;
        m_canRead = (mode & FileMode_Read) != 0;
        m_canWrite = (mode & FileMode_Write) != 0;
        m_open = true;
        return 1;
    }
    return 0;
}

void BlockStream::Close() { m_open = false; }

bbool BlockStream::Read(void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = 0;
    u32 count = 0;
    if (m_open && m_canRead) {
        u32 available = 0;
        s32 left = Min<s32>(m_size - m_position, size);
        while (left > 0) {
            const u8* from = Find(m_position, available);
            u32 length = Min<u32>(available, left);
            CopyMemory(data, from, length);
            m_position += length;
            data = static_cast<u8*>(data) + length;
            left -= length;
            count += length;
        }
        result = 1;
    }
    if (done)
        *done = count;
    return result;
}

bbool BlockStream::Write(const void* data, u32 size, u32* done)
{
    ScopedLock lock(m_mutex);
    bbool result = 0;
    u32 count = 0;
    if (m_open && m_owned && m_canWrite) {
        u32 available = 0;
        u8* to;
        u8* block;
        while (size != 0 && (to = Find(m_position, available)) != NULL) {
            u32 length = Min(available, size);
            CopyMemory(to, data, length);
            m_position += length;
            data = static_cast<const u8*>(data) + length;
            count += length;
            size -= length;
            m_size = Max(m_size, m_position);
        }
        u32 end = GetEnd();
        if (end < m_position) {
            u32 gap = m_position - end;
            block = static_cast<u8*>(Allocate(gap, MemoryId_Stream));
            FillMemory(block, 0, gap);
            AddBlock(block, end, gap);
            m_size = Max(m_size, m_position);
        }
        if (size != 0) {
            available = Max(m_blockSize, size);
            block = static_cast<u8*>(Allocate(available, MemoryId_Stream));
            CopyMemory(block, data, size);
            AddBlock(block, m_position, available);
            count += size;
            m_position += size;
        }
        m_size = Max(m_size, m_position);
        m_time = s_time++;
        result = 1;
    }
    if (done)
        *done = count;
    return result;
}

u64 BlockStream::Seek(u64 offset, u16 origin)
{
    ScopedLock lock(m_mutex);
    u32 end = m_canWrite ? m_capacity : m_size;
    if (m_open) {
        switch (origin) {
        case SeekOrigin_Begin:
            m_position = Max<u32>(0, Min<u32>(offset, end));
            break;
        case SeekOrigin_Current:
            m_position = Max<u32>(0, Min<u32>(m_position + static_cast<u32>(offset), end));
            break;
        case SeekOrigin_End:
            m_position = Max<u32>(0, Min<u32>(m_size + static_cast<u32>(offset), end));
            break;
        }
    }
    return m_position;
}

void BlockStream::AddBlock(u8* data, u32 offset, u32 size)
{
    Block block;
    block.m_data = data;
    block.m_offset = offset;
    block.m_size = size;
    m_blocks.push_back(block);
}

u8* BlockStream::Find(u32 position, u32& available)
{
    for (Blocks::iterator i = m_blocks.begin(), end = m_blocks.end(); i != end; ++i) {
        Block& block = *i;
        if (block.m_offset <= position && block.m_offset + block.m_size > position) {
            u32 start = position - block.m_offset;
            available = block.m_size - start;
            return block.m_data + start;
        }
    }
    return NULL;
}

void BlockStream::FreeBlocks()
{
    for (Blocks::iterator i = m_blocks.begin(), end = m_blocks.end(); i != end; ++i)
        Free(i->m_data);
    m_blocks.clear();
}

u32 BlockStream::GetEnd()
{
    u32 result = 0;
    for (Blocks::iterator i = m_blocks.begin(), end = m_blocks.end(); i != end; ++i)
        result = Max(i->m_offset + i->m_size, result);
    return result;
}

}  // namespace engine
