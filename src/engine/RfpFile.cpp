#include "WiiFile.h"
#include "Engine.h"

namespace engine {

u32 HostOpen(const char* name, u32 flags);
s32 HostClose(u32 file);
u32 HostRead(u32 file, void* data, u32 size);
u32 HostWrite(u32 file, const void* data, u32 size);
u32 HostSeek(u32 file, u32 offset, u32 origin);

enum HostFlag {
    HostFlag_Read = 0x1,
    HostFlag_Write = 0x2,
    HostFlag_Create = 0x200
};

RfpFile::RfpFile() : m_file(c_noFile) {}

RfpFile::~RfpFile()
{
    if (m_file != c_noFile)
        Close();
}

bbool RfpFile::Open(const Path& path, u32 mode, u32 unk)
{
    Close();

    String8 name = GetFiles()->MakeName(path);
    u32 flags = 0;
    if (mode & FileMode_Read)
        flags |= HostFlag_Read;
    if (mode & FileMode_Write)
        flags |= HostFlag_Write;
    if (mode & FileMode_Create)
        flags |= HostFlag_Create;
    m_file = HostOpen(name.CStr(), flags);
    if (m_file == c_noFile)
        return 0;
    return 1;
}

void RfpFile::Close()
{
    if (m_file != c_noFile)
    {
        HostClose(m_file);
        m_file = c_noFile;
    }
}

u64 RfpFile::GetSize()
{
    u32 position = HostSeek(m_file, 0, SeekOrigin_Current);
    u32 size = HostSeek(m_file, 0, SeekOrigin_End);
    HostSeek(m_file, position, SeekOrigin_Begin);
    return size;
}

bbool RfpFile::Read(void* data, u32 size, u32* done)
{
    *done = 0;
    if (m_file != c_noFile)
    {
        u8* to;
        u32 total;
        u32 left = size;
        to = static_cast<u8*>(data);
        total = 0;
        while (left)
        {
            u32 count = left > c_maxBlock ? c_maxBlock : left;
            u32 result = HostRead(m_file, to, count);
            if (result == c_noFile)
                break;
            total += result;
            left -= count;
            to += count;
        }
        *done = total;
    }
    return *done;
}

bbool RfpFile::Write(const void* data, u32 size, u32* done)
{
    bbool ok = 0;
    *done = 0;
    if (m_file != c_noFile)
    {
        const u8* from;
        u32 total;
        u32 left = size;
        from = static_cast<const u8*>(data);
        total = 0;
        while (left)
        {
            u32 count = left > c_maxBlock ? c_maxBlock : left;
            u32 result = HostWrite(m_file, from, count);
            if (result == c_noFile)
                break;
            total += result;
            left -= count;
            from += count;
        }
        *done = total;
        ok = total == size;
    }
    return ok;
}

u64 RfpFile::Seek(u64 offset, u16 origin)
{
    if (m_file == c_noFile)
        return 0;

    u32 from;
    if (origin == SeekOrigin_Begin)
        from = 0;
    else if (origin == SeekOrigin_Current)
        from = 1;
    else if (origin == SeekOrigin_End)
        from = 2;
    return HostSeek(m_file, offset, from);
}

void* RfpFile::GetHandle()
{
    if (m_file == c_noFile)
        return reinterpret_cast<void*>(-1);
    return &m_file;
}

// The debugger's file functions. They do nothing in the released game
u32 HostOpen(const char* name, u32 flags) { return -1; }
s32 HostClose(u32 file) { return 0; }
u32 HostRead(u32 file, void* data, u32 size) { return -1; }
u32 HostWrite(u32 file, const void* data, u32 size) { return -1; }
u32 HostSeek(u32 file, u32 offset, u32 origin) { return -1; }

}  // namespace engine
