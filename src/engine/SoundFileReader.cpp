#include "SoundFile.h"
#include "Engine.h"
#include "File.h"

namespace engine {

SoundFileReader::SoundFileReader() : m_position(0), m_file(NULL), m_size(0) { m_isWriter = 0; }

SoundFileReader::~SoundFileReader() { Close(); }

void SoundFileReader::SetPath(const Path& path) { m_path = path; }

bbool SoundFileReader::Open(const char* path) { return Open(GetFiles()->MakePath(path)); }

bbool SoundFileReader::Open(const Path& path)
{
    if (m_file)
        Close();
    m_file = GetFileServer()->Open(path, 2);
    if (!m_file)
    {
        m_size = 0;
        return 0;
    }
    m_size = m_file->GetSize();
    m_path.Reset();
    return 1;
}

void SoundFileReader::Close()
{
    if (m_file)
        GetFileServer()->Close(m_file);
    m_file = NULL;
}

u64 SoundFileReader::Read(void* to, u64 size)
{
    u32 done = 0;
    if (!m_path.IsDefault())
    {
        if (Open(m_path) && m_position)
            Seek(m_position, 0);
        m_position = 0;
    }
    if (m_file)
        m_file->Read(to, size, &done);
    return done;
}

s64 SoundFileReader::Seek(s64 offset, u32 origin)
{
    s64 position = 0;
    if (!m_path.IsDefault())
    {
        m_position = offset;
        position = m_position;
    }
    else if (m_file)
    {
        const s32 from = origin;
        if (from == 0)
            position = m_file->Seek(offset, 0);
        else if (from == 1)
            position = m_file->Seek(offset, 1);
    }
    return position;
}

u64 SoundFileReader::GetPosition()
{
    if (!m_path.IsDefault())
        return m_position;
    if (m_file)
        return m_file->Seek(0, 1);
    return 0;
}

u64 SoundFileReader::GetSize()
{
    if (m_file)
        return m_size;
    return 0;
}

}  // namespace engine
