#include "WiiFile.h"
#include "Pack.h"

#include <algorithm>

namespace engine {

PackFile::PackFile() : m_file(0), m_position(0), m_isOpen(0) {}

PackFile::~PackFile()
{
    if (m_isOpen)
        Close();
}

bbool PackFile::Open(const Path& path, u32 mode, u32 unk)
{
    String8 name;
    path.ToString(name);
    if (mode & FileMode_Create)
        GetPack()->Delete(name.CStr());
    m_isOpen = GetPack()->Open(name.CStr(), mode, m_file);
    return m_isOpen;
}

bbool PackFile::Read(void* data, u32 size, u32* done)
{
    u32 count = 0;
    bbool result = m_isOpen && GetPack()->Read(data, size, m_position, m_file, count);
    if (done)
        *done = count;
    return result;
}

bbool PackFile::Read(void* data, u32 size)
{
    u32 done = 0;
    return Read(data, size, &done);
}

bbool PackFile::Write(const void* data, u32 size, u32* done)
{
    u32 count = 0;
    bbool result = m_isOpen && GetPack()->Write(data, size, m_position, m_file, count);
    if (done)
        *done = count;
    return result;
}

bbool PackFile::Write(const void* data, u32 size)
{
    u32 done = 0;
    return Write(data, size, &done);
}

void PackFile::Close()
{
    if (m_isOpen)
    {
        m_position = 0;
        m_isOpen = !GetPack()->Close(m_file);
    }
}

u64 PackFile::GetSize()
{
    PackEntry entry;
    if (m_isOpen && GetPack()->GetEntry(m_file, entry))
        return entry.m_size;
    return 0;
}

u64 PackFile::Seek(u64 offset, u16 origin)
{
    switch (origin)
    {
    case SeekOrigin_Begin:
    {
        s32 size = GetSize();
        m_position = std::max<s32>(0, std::min<s32>(size, offset));
        break;
    }
    case SeekOrigin_Current:
    {
        s32 size = GetSize();
        m_position = std::max<s32>(0, std::min<s32>(size, static_cast<s64>(m_position) + static_cast<s64>(offset)));
        break;
    }
    case SeekOrigin_End:
    {
        s32 size = GetSize();
        m_position = std::max<s32>(0, std::min<s32>(size, offset + size));
        break;
    }
    }
    return m_position;
}

bbool PackDelete(const Path& path)
{
    String8 name;
    path.ToString(name);
    return GetPack()->Delete(name.CStr());
}

bbool PackListFiles(const Path& path, Vector<FileEntry>& files, bbool unk)
{
    String8 name;
    path.ToString(name);
    FileEntry file;
    Pack::Directory directory;
    bbool result = GetPack()->OpenDirectory(name.CStr(), directory);
    if (result)
    {
        String8 full;
        PackEntry entry;
        while (GetPack()->ReadDirectory(directory, entry))
        {
            full = name;
            full += entry.m_name;
            if (entry.m_isDirectory)
            {
                Path sub(full, 0);
                sub.AddSlash();
                PackListFiles(sub, files, unk);
            }
            else
            {
                file.m_path.Set(full, 0, 1);
                file.m_size = entry.m_size;
                file.m_time = 0;
                files.push_back(file);
            }
        }
        result = GetPack()->CloseDirectory(directory);
    }
    return result;
}

bbool PackFileExists(const Path& path)
{
    String8 name;
    path.ToString(name);
    PackEntry entry;
    return GetPack()->GetEntry(name.CStr(), entry);
}

bbool PackDirectoryExists(const Path& path)
{
    String8 name;
    path.ToString(name);
    return GetPack()->DirectoryExists(name.CStr());
}

bbool PackCreateDirectory(const Path& path)
{
    String8 name;
    path.ToString(name);
    return GetPack()->CreateDirectory(name.CStr());
}

}  // namespace engine
