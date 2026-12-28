#ifndef ENGINE_MEMORY_FILE_H
#define ENGINE_MEMORY_FILE_H

#include "File.h"
#include "Thread.h"

namespace engine {

// A file that is only in the memory
class MemoryFile : public BaseFile {
public:
    MemoryFile(u64 capacity);
    virtual ~MemoryFile();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime();
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);

private:
    Mutex m_mutex;
    u8* m_data;
    u64 m_capacity;
    u64 m_size;
    u64 m_position;
    u64 m_time;
    bool m_owned;  // the memory is the file's own
    bool m_canRead;
    bool m_canWrite;
    bool m_open;

    static volatile u64 s_time;  // counts the writes
};

}  // namespace engine

#endif  // ENGINE_MEMORY_FILE_H
