#ifndef ENGINE_VERTEX_BUFFER_H
#define ENGINE_VERTEX_BUFFER_H

#include "SmallVector.h"
#include "Thread.h"

namespace engine {

// Memory for vertices. A dynamic one is a part of the manager's buffer, and
// is only valid for one frame
class VertexBuffer {
public:
    VertexBuffer();
    ~VertexBuffer();

    void Destroy();
    void Lock(void*& data);
    void Lock(void*& data, u32 offset, u32 size, u32 mode);
    void Unlock();
    void Flush(u32 offset, u32 size);

    // Without memory yet
    void Init(u32 count, u32 format, u32 stride, bbool isDynamic)
    {
        m_count = count;
        m_stride = stride;
        m_size = m_count * m_stride;
        m_format = format;
        m_isDynamic = isDynamic;
        m_unk1C = 0;
    }
    void ClearPointers()
    {
        m_end = NULL;
        m_locked = NULL;
    }

    u32 GetFormat() const { return m_format; }
    u32 GetCount() const { return m_count; }
    u32 GetStride() const { return m_stride; }
    void* GetData() const { return m_data; }

private:
    friend class VertexBufferManager;

    u32 m_format;
    u32 m_count;
    u32 m_stride;
    void* m_data;
    u32 m_unk10;
    u32 m_offset;  // in the manager's buffer
    u32 m_size;
    u32 m_unk1C;
    u32 m_lockedSize;
    bbool m_isEmpty;
    u8* m_end;  // of what was written
    u32 m_unk2C;
    void* m_locked;
    bbool m_isDynamic;
};

class IndexBuffer {
public:
    IndexBuffer() : m_data(NULL)
    {
        m_count = 0;
        m_unk8 = 0;
    }
    ~IndexBuffer();

    void Lock(u16*& data);
    void Unlock();

private:
    friend class VertexBufferManager;

    u32 m_count;
    void* m_data;
    u32 m_unk8;
};

// Makes the buffers, and gives access to their memory. The names are guesses
class VertexBufferManager {
public:
    VertexBufferManager();
    ~VertexBufferManager();

    // The size of the buffer for the dynamic ones
    void Init(u32 size, u32 alignment);
    void Shutdown();
    VertexBuffer* CreateVertexBuffer(u32 count, u32 format, u32 stride, bbool isDynamic, u32 unk);
    void DestroyVertexBuffer(VertexBuffer* buffer);
    void Lock(VertexBuffer* buffer, void*& data);
    void Unlock(VertexBuffer* buffer);
    // After less was written than expected
    void Unlock(VertexBuffer* buffer, u32 size);
    IndexBuffer* CreateIndexBuffer(u32 count, u32 unk);
    void DestroyIndexBuffer(IndexBuffer* buffer);
    void BeginFrame();
    void EndFrame();
    // Destroys the buffers that aren't in use any more
    void DestroyOld();
    void DestroyLater(VertexBuffer* buffer, s32 frames);
    void DestroyLater(IndexBuffer* buffer, s32 frames);

private:
    template <class T>
    struct Old {
        s32 m_frames;  // until it can be destroyed
        T* m_buffer;
    };

    bbool LockDynamic(u32 size, VertexBuffer* buffer, void*& data);
    void Reset();
    void WaitForGpu();
    void UnlockDynamic(VertexBuffer* buffer);

    u32 Align(u32 size) const { return (size + m_alignment - 1) & ~(m_alignment - 1); }

    Mutex m_vertexMutex;
    Mutex m_indexMutex;
    SmallVector<Old<VertexBuffer>, 1, 5> m_oldVertexBuffers;
    SmallVector<Old<IndexBuffer>, 1, 5> m_oldIndexBuffers;
    // For all dynamic buffers. It is used as a ring
    VertexBuffer* m_buffer;
    u32 m_alignment;
    u32 m_offset;
    volatile u32 m_usedEnd;  // the GPU still needs what is behind it
    u32 m_frameEnd;
};

}  // namespace engine

#endif  // ENGINE_VERTEX_BUFFER_H
