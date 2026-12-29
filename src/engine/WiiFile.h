#ifndef ENGINE_WII_FILE_H
#define ENGINE_WII_FILE_H

#include "File.h"
#include "Vector.h"

#include <revolution/dvd.h>

namespace engine {

// What reads for a buffer
class BufferSource {
public:
    virtual ~BufferSource() {}
    virtual u32 ReadAt(void* data, u32 offset, u32 size) = 0;
};

// Reads a file in large blocks. What was read is at the end of the memory
class ReadBuffer {
public:
    ReadBuffer(u32 size, u32 fileSize, BufferSource* source);
    ~ReadBuffer();

    u32 Read(void* to, u32 size);
    u64 Seek(u64 offset, u16 origin);
    u32 Fill(u32 start, u32 count);

    u32 GetPosition() const { return m_position; }

private:
    void UpdateAvailable();

    u32 m_size;
    u8* m_data;
    u32 m_start;  // the part of the file that is in the memory
    u32 m_count;
    u32 m_available;  // how much of it is after the position
    u32 m_position;
    u32 m_fileSize;
    BufferSource* m_source;
};

// A file on the disc
class DiscFile : public BaseFile, public BufferSource {
public:
    DiscFile();
    virtual ~DiscFile();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime() { return 0; }
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size)
    {
        u32 done;
        return Read(data, size, &done);
    }
    virtual bbool Write(const void* data, u32 size, u32* done) { return 0; }
    virtual bbool Write(const void* data, u32 size) { return 0; }
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual void* GetHandle();
    virtual u32 ReadAt(void* data, u32 offset, u32 size);

private:
    static const s32 c_noEntry = -1;
    static const u32 c_bufferSize = 0x4000;

    s32 ReadDisc(void* data, u32 size, u32 offset);
    u32 ReadBuffered(s32& size, u8*& to);

    DVDFileInfo m_info;
    s32 m_entry;
    ReadBuffer* m_buffer;
    u32 m_retries;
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

struct PackedFile;

// A file in "ps.bin", which holds many files, in the console's memory
class PackFile : public BaseFile {
public:
    PackFile();
    virtual ~PackFile();
    virtual bbool Open(const Path& path, u32 mode, u32 unk);
    virtual u64 GetTime() { return 0; }
    virtual bbool Read(void* data, u32 size, u32* done);
    virtual bbool Read(void* data, u32 size);
    virtual bbool Write(const void* data, u32 size, u32* done);
    virtual bbool Write(const void* data, u32 size);
    virtual void Close();
    virtual u64 GetSize();
    virtual u64 Seek(u64 offset, u16 origin);
    virtual void* GetHandle() { return &m_file; }

private:
    PackedFile* m_file;
    u32 m_position;
    bbool m_isOpen;
};

bbool PackDelete(const Path& path);
bbool PackListFiles(const Path& path, Vector<FileEntry>& files, bbool unk);
bbool PackFileExists(const Path& path);
bbool PackCreateDirectory(const Path& path);
bbool PackDeleteDirectory(const Path& path);

}  // namespace engine

#endif  // ENGINE_WII_FILE_H
