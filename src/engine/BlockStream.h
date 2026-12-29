#ifndef ENGINE_BLOCK_STREAM_H
#define ENGINE_BLOCK_STREAM_H

#include "File.h"
#include "StdAllocator.h"
#include "Thread.h"

#include <list>

namespace engine {

class Stream {
public:
    virtual ~Stream() {}
    virtual bbool Open(const Path& path, u32 mode) = 0;
    virtual void Close() = 0;
    virtual bbool Read(void* data, u32 size, u32* done) = 0;
    virtual bbool Write(const void* data, u32 size, u32* done) = 0;
    virtual u64 Seek(u64 offset, u16 origin) = 0;
    virtual u64 GetSize() = 0;
};

// A file in the memory that gets more of it as it grows
class BlockStream : public Stream {
public:
    BlockStream(u64 capacity);
    BlockStream(const BlockStream& x);
    virtual ~BlockStream();
    virtual bbool Open(const Path& path, u32 mode);
    virtual void Close();
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual u64 Seek(u64 offset, u16 origin);
    virtual u64 GetSize() { return m_size; }

    u64 GetTime() const { return m_time; }

private:
    struct Block {
        u8* m_data;
        u32 m_offset;
        u32 m_size;
    };
    typedef std::list<Block, StdAllocator> Blocks;

    void AddBlock(u8* data, u32 offset, u32 size);
    u8* Find(u32 position, u32& available);
    void FreeBlocks();
    u32 GetEnd();

    Mutex m_mutex;
    Blocks m_blocks;
    u32 m_unk28;
    u32 m_capacity;
    u32 m_size;
    u32 m_position;
    u32 m_blockSize;
    u64 m_time;
    bool m_owned;  // the blocks are the file's own
    bool m_canRead;
    bool m_canWrite;
    bool m_open;

    static volatile u64 s_time;  // counts the writes
};

}  // namespace engine

#endif  // ENGINE_BLOCK_STREAM_H
