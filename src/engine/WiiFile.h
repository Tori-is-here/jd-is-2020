#ifndef ENGINE_WII_FILE_H
#define ENGINE_WII_FILE_H

#include "File.h"
#include "Vector.h"

#include <revolution/dvd.h>

namespace engine {

// What reads for a buffer
class BufferSource {
public:
    virtual bbool ReadAt(void* data, u32 offset, u32 size) = 0;
};

// A file on the disc
class DiscFile : public BaseFile, public BufferSource {
public:
    DiscFile();
    virtual ~DiscFile();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime();
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual void* GetHandle();
    virtual bbool ReadAt(void* data, u32 offset, u32 size);

private:
    DVDFileInfo m_info;
    s32 m_entry;
    void* m_buffer;
    u32 m_unk50;
};

// A file on the computer that a development kit is connected to. The path starts
// with "rfp:"
class RfpFile : public BaseFile {
public:
    RfpFile();
    virtual ~RfpFile();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime() { return 0; }
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size)
    {
        u32 done;
        return Read(data, size, &done);
    }
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size)
    {
        u32 done;
        return Write(data, size, &done);
    }
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual void* GetHandle();

private:
    static const u32 c_noFile = 0xFFFFFFFF;
    static const u32 c_maxBlock = 0xF00;

    u32 m_file;
};

// A file in the console's memory
class NandFile : public BaseFile {
public:
    NandFile();
    virtual ~NandFile();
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
    u32 m_unk8;
    u32 m_unkC;
    u32 m_unk10;
};

bbool NandDelete(const Path& path);
bbool NandListFiles(const Path& path, Vector<FileEntry>& files, bbool unk);
bbool NandFileExists(const Path& path);
bbool NandDirectoryExists(const Path& path);
bbool NandCreateDirectory(const Path& path);

}  // namespace engine

#endif  // ENGINE_WII_FILE_H
