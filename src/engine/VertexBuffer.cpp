#include "VertexBuffer.h"

#include "GfxAdapter.h"

#include <revolution/gx.h>

namespace engine {

VertexBuffer::VertexBuffer()
    : m_format(0), m_count(0), m_stride(0), m_data(NULL), m_unk10(0), m_offset(0), m_size(0), m_unk1C(0), m_lockedSize(0), m_isEmpty(0), m_end(NULL), m_locked(NULL),
      m_isDynamic(0)
{
    m_unk2C = 0;
}

VertexBuffer::~VertexBuffer()
{
    Destroy();
}

void VertexBuffer::Destroy()
{
    if (m_data)
        GetGfx()->DestroyVertexMemory(this);
}

inline void VertexBuffer::Lock(void*& data, u32 offset, u32 size, u32 mode)
{
    GetGfx()->LockVertexMemory(this, data, offset, size, mode);
    m_locked = data;
}

void VertexBuffer::Lock(void*& data)
{
    Lock(data, 0, m_count * m_stride, 0);
}

void VertexBuffer::Unlock()
{
    GetGfx()->UnlockVertexMemory(this);
    ClearPointers();
}

inline void VertexBuffer::Flush(u32 offset, u32 size)
{
    GetGfx()->FlushVertexMemory(this, offset, size);
    ClearPointers();
}

inline IndexBuffer::~IndexBuffer()
{
    GetGfx()->DestroyIndexMemory(this);
}

void IndexBuffer::Lock(u16*& data)
{
    GetGfx()->LockIndexMemory(this, data);
}

void IndexBuffer::Unlock()
{
    GetGfx()->UnlockIndexMemory(this);
}

VertexBufferManager::VertexBufferManager() : m_buffer(NULL), m_alignment(0), m_offset(0), m_usedEnd(0), m_frameEnd(0)
{
    m_vertexMutex.Init();
    m_indexMutex.Init();
}

VertexBufferManager::~VertexBufferManager()
{
    Shutdown();
    m_vertexMutex.Shutdown();
    m_indexMutex.Shutdown();
}

void VertexBufferManager::Init(u32 size, u32 alignment)
{
    VertexBuffer* buffer = new (MemoryId_VertexBuffer) VertexBuffer;
    m_buffer = buffer;
    buffer->Init(0, 0, 0, 1);
    buffer->m_size = size;
    GetGfx()->CreateVertexMemory(buffer);
    m_alignment = alignment;
    Reset();
}

void VertexBufferManager::Shutdown()
{
    if (m_buffer)
        delete m_buffer;
    m_buffer = NULL;
}

VertexBuffer* VertexBufferManager::CreateVertexBuffer(u32 count, u32 format, u32 stride, bbool isDynamic, u32 unk)
{
    GetGfx()->Lock();
    VertexBuffer* buffer = new (MemoryId_VertexBuffer) VertexBuffer;
    buffer->m_unk2C = unk;
    if (isDynamic)
    {
        buffer->m_count = count;
        buffer->m_stride = stride;
        buffer->m_size = count * stride;
        buffer->m_format = format;
        buffer->m_isDynamic = isDynamic;
    }
    else
    {
        buffer->Init(count, format, stride, isDynamic);
        if (buffer->m_size)
            GetGfx()->CreateVertexMemory(buffer);
    }
    GetGfx()->Unlock();
    return buffer;
}

void VertexBufferManager::DestroyVertexBuffer(VertexBuffer* buffer)
{
    GetGfx()->Lock();
    if (buffer)
    {
        // The memory isn't its own
        if (m_buffer && buffer->m_data == m_buffer->m_data)
            buffer->m_data = NULL;
        delete buffer;
    }
    GetGfx()->Unlock();
}

void VertexBufferManager::Lock(VertexBuffer* buffer, void*& data)
{
    GetGfx()->Lock();
    if (buffer->m_isDynamic)
        LockDynamic(buffer->m_count * buffer->m_stride, buffer, data);
    else
        buffer->Lock(data);
    GetGfx()->Unlock();
}

void VertexBufferManager::Unlock(VertexBuffer* buffer)
{
    GetGfx()->Lock();
    if (buffer->m_isDynamic)
        UnlockDynamic(buffer);
    else
        buffer->Unlock();
    GetGfx()->Unlock();
}

void VertexBufferManager::Unlock(VertexBuffer* buffer, u32 size)
{
    if (buffer->m_isDynamic)
    {
        if (size == 0)
        {
            buffer->m_isEmpty = 1;
            m_offset -= buffer->m_lockedSize;
        }
        else
            m_offset -= buffer->m_lockedSize - Align(size);
        UnlockDynamic(buffer);
    }
    else
        buffer->Unlock();
}

IndexBuffer* VertexBufferManager::CreateIndexBuffer(u32 count, u32 unk)
{
    GetGfx()->Lock();
    IndexBuffer* buffer = new (MemoryId_VertexBuffer) IndexBuffer;
    buffer->m_count = count;
    buffer->m_unk8 = unk;
    GetGfx()->CreateIndexMemory(buffer);
    GetGfx()->Unlock();
    return buffer;
}

void VertexBufferManager::DestroyIndexBuffer(IndexBuffer* buffer)
{
    GetGfx()->Lock();
    delete buffer;
    GetGfx()->Unlock();
}

bbool VertexBufferManager::LockDynamic(u32 size, VertexBuffer* buffer, void*& data)
{
    size = (size + m_alignment - 1) & ~(m_alignment - 1);
    if (m_offset < m_usedEnd)
    {
        if (m_usedEnd - m_offset <= size)
            WaitForGpu();
        if (m_offset + size > m_buffer->m_size)
            m_offset = 0;
    }
    else if (m_offset > m_usedEnd)
    {
        if (m_offset + size > m_buffer->m_size)
        {
            m_offset = 0;
            if (size >= m_usedEnd)
                WaitForGpu();
        }
    }
    else
        WaitForGpu();

    m_buffer->Lock(data, m_offset, size, 2);
    buffer->m_locked = data;
    buffer->m_data = m_buffer->m_data;
    buffer->m_offset = m_offset;
    buffer->m_lockedSize = size;
    m_offset += size;
    GXRedirectWriteGatherPipe(data);
    return 1;
}

void VertexBufferManager::Reset()
{
    m_offset = 0;
    m_usedEnd = -1;
    m_frameEnd = -1;
}

void VertexBufferManager::WaitForGpu()
{
    GetGfx()->WaitForGpu();
    m_usedEnd = -1;
    m_frameEnd = -1;
}

void VertexBufferManager::UnlockDynamic(VertexBuffer* buffer)
{
    m_buffer->m_isEmpty = buffer->m_isEmpty;
    if (buffer->m_end)
    {
        m_buffer->m_isEmpty = 1;
        // Only whole blocks of 32 bytes are written to the memory
        u32 count = ((u32(buffer->m_end) + 31) & ~31) - u32(buffer->m_end);
        count /= sizeof(u32);
        for (s32 i = 0; i < count; ++i)
            GXWGFifo.u32 = 0;
        buffer->m_lockedSize = 0;
    }
    GXRestoreWriteGatherPipe();
    buffer->ClearPointers();
    m_buffer->Flush(buffer->m_offset, buffer->m_lockedSize);
    buffer->m_lockedSize = 0;
}

void VertexBufferManager::BeginFrame()
{
    m_usedEnd = m_frameEnd;
}

void VertexBufferManager::EndFrame()
{
    m_frameEnd = m_offset - 1;
}

void VertexBufferManager::DestroyOld()
{
    {
        ScopedLock lock(m_vertexMutex);
        for (u32 i = 0; i < m_oldVertexBuffers.GetSize(); ++i)
        {
            Old<VertexBuffer>& old = m_oldVertexBuffers[i];
            if (old.m_frames <= 0)
            {
                DestroyVertexBuffer(old.m_buffer);
                m_oldVertexBuffers.RemoveAt(i);
                --i;
            }
            else
                --old.m_frames;
        }
        if (m_oldVertexBuffers.GetSize() == 0)
            m_oldVertexBuffers.Clear();
    }
    ScopedLock lock(m_indexMutex);
    for (u32 i = 0; i < m_oldIndexBuffers.GetSize(); ++i)
    {
        Old<IndexBuffer>& old = m_oldIndexBuffers[i];
        if (old.m_frames <= 0)
        {
            DestroyIndexBuffer(old.m_buffer);
            m_oldIndexBuffers.RemoveAt(i);
            --i;
        }
        else
            --old.m_frames;
    }
    if (m_oldIndexBuffers.GetSize() == 0)
        m_oldIndexBuffers.Clear();
}

void VertexBufferManager::DestroyLater(VertexBuffer* buffer, s32 frames)
{
    ScopedLock lock(m_vertexMutex);
    Old<VertexBuffer> entry;
    entry.m_frames = frames;
    entry.m_buffer = buffer;
    const Old<VertexBuffer>& old = entry;
    m_oldVertexBuffers.Add(old);
}

void VertexBufferManager::DestroyLater(IndexBuffer* buffer, s32 frames)
{
    ScopedLock lock(m_indexMutex);
    Old<IndexBuffer> entry;
    entry.m_frames = frames;
    entry.m_buffer = buffer;
    const Old<IndexBuffer>& old = entry;
    m_oldIndexBuffers.Add(old);
}

}  // namespace engine
