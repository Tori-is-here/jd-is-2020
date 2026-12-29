#ifndef ENGINE_NAND_FILE_H
#define ENGINE_NAND_FILE_H

#include "File.h"

#include <revolution/nand.h>

namespace engine {

// A file of its own in the console's memory
class NandFile : public BaseFile {
public:
    NandFile();
    virtual ~NandFile();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime() { return 0; }
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual void* GetHandle() { return &m_info; }

    bbool IsOpen() const { return m_isOpen; }

private:
    bbool Create(const char* name, u32 mode);
    bbool ReadUnaligned(void* data, u32 size, u32* done);
    bbool WriteUnaligned(const void* data, u32 size, u32* done);

    bbool HasBuffer()
    {
        bbool result = m_buffer != NULL;
        if (!result)
        {
            m_buffer = AllocateAligned(c_bufferSize, 32, MemoryId_File, 0);
            result = m_buffer != NULL;
        }
        return result;
    }

    static const u32 c_bufferSize = 0x1000;

    NANDFileInfo m_info;
    bbool m_isOpen;
    void* m_buffer;
};

}  // namespace engine

#endif  // ENGINE_NAND_FILE_H
