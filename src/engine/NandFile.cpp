#include "NandFile.h"

#include <algorithm>

namespace engine {

const u32 NandFile::c_bufferSize;

NandFile::NandFile() : m_isOpen(0), m_buffer(NULL)
{
    FillMemory(&m_info, 0, sizeof(m_info));
}

NandFile::~NandFile()
{
    if (m_isOpen)
        Close();
    if (m_buffer)
    {
        FreeAligned(m_buffer);
        m_buffer = NULL;
    }
}

bbool NandFile::Open(const Path& path, u32 mode, u32 unk)
{
    if (m_isOpen)
    {
        Close();
        m_isOpen = 0;
    }
    String8 name;
    path.ToString(name);
    String8 full;
    if (unk & FileMode_Temporary)
    {
        full = String8("/tmp/");
        full += name;
    }
    else
        full = name;
    if (mode & FileMode_Create)
    {
        if (!Create(full.CStr(), mode))
            return 0;
    }
    u32 access = NAND_ACCESS_NONE;
    if (mode & FileMode_Read)
        access |= NAND_ACCESS_READ;
    if (mode & FileMode_Write)
        access |= NAND_ACCESS_WRITE;
    if (NANDOpen(full.CStr(), &m_info, access) == NAND_RESULT_OK)
    {
        m_isOpen = 1;
        return 1;
    }
    return 0;
}

bbool NandFile::Read(void* data, u32 size, u32* done)
{
    if (reinterpret_cast<u32>(data) % 32 == 0 && size % 32 == 0)
    {
        s32 result = NANDRead(&m_info, data, size);
        if (done)
            *done = result;
        return result >= 0;
    }
    return ReadUnaligned(data, size, done);
}

bbool NandFile::Read(void* data, u32 size)
{
    return Read(data, size, NULL);
}

bbool NandFile::Write(const void* data, u32 size, u32* done)
{
    if (reinterpret_cast<u32>(data) % 32 == 0)
    {
        if (size && data)
        {
            s32 result = NANDWrite(&m_info, data, size);
            if (done)
                *done = result;
            if (result >= 0)
                return 1;
        }
        return 0;
    }
    return WriteUnaligned(data, size, done);
}

bbool NandFile::Write(const void* data, u32 size)
{
    return Write(data, size, NULL);
}

void NandFile::Close()
{
    if (m_isOpen)
        NANDClose(&m_info);
    m_isOpen = 0;
}

u64 NandFile::GetSize()
{
    u32 size;
    if (NANDGetLength(&m_info, &size) == NAND_RESULT_OK)
        return size;
    return 0;
}

u64 NandFile::Seek(u64 offset, u16 origin)
{
    return NANDSeek(&m_info, offset, origin);
}

bbool NandFile::Create(const char* name, u32 mode)
{
    u32 perm = NAND_PERM_RUSR;
    if (mode & FileMode_Write)
        perm |= NAND_PERM_WUSR;
    s32 result = NANDCreate(name, perm, 0);
    if (result == NAND_RESULT_OK || result == NAND_RESULT_EXISTS)
        return 1;
    return 0;
}

bbool NandFile::ReadUnaligned(void* data, u32 size, u32* done)
{
    bbool result = HasBuffer();
    u8* to = static_cast<u8*>(data);
    u32 left = size;
    u32 total = 0;
    while (left && result)
    {
        u32 count = std::min<u32>(c_bufferSize, left);
        u32 aligned = (count + 31) & ~31;
        u32 read = 0;
        result = Read(m_buffer, aligned, &read) && (read == count || read == aligned);
        if (result)
        {
            CopyMemory(to, m_buffer, count);
            total += count;
            to += count;
            left -= count;
        }
    }
    if (done)
        *done = total;
    return result;
}

bbool NandFile::WriteUnaligned(const void* data, u32 size, u32* done)
{
    bbool result = HasBuffer();
    const u8* from = static_cast<const u8*>(data);
    u32 left = size;
    u32 total = 0;
    while (left && result)
    {
        u32 count = std::min<u32>(c_bufferSize, left);
        CopyMemory(m_buffer, from, count);
        u32 written = 0;
        result = Write(m_buffer, count, &written);
        from += count;
        total += written;
        left -= count;
    }
    if (done)
        *done = total;
    return result;
}

}  // namespace engine
