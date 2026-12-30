#include "FileVideoStream.h"

#include "Engine.h"
#include "File.h"

namespace engine {

using videodecoder::DecoderError;

FileVideoStream::FileVideoStream(const Path& path) : m_position(0), m_size(0), m_file(NULL), m_path(path) {}

FileVideoStream::~FileVideoStream()
{
}

void FileVideoStream::Release()
{
    delete this;
}

int FileVideoStream::Open()
{
    bbool isOpen = 0;
    if (!m_file)
    {
        m_file = GetFileServer()->Open(m_path, FileMode_Read);
        if (m_file)
            m_size = m_file->GetSize();
        isOpen = m_file != NULL;
    }
    return isOpen;
}

void FileVideoStream::Close()
{
    if (m_file)
    {
        GetFileServer()->Close(m_file);
        m_file = NULL;
        m_size = 0;
    }
}

bool FileVideoStream::Read(void* data, long long size, long long* read)
{
    if (m_file)
    {
        u32 done = 0;
        bbool ok = m_file->Read(data, size, &done);
        if (read)
            *read = done;
        return ok != 0;
    }
    return false;
}

bool FileVideoStream::Seek(long long position)
{
    if (m_file)
    {
        m_file->Seek(position, SeekOrigin_Begin);
        return true;
    }
    return false;
}

int FileVideoStream::IsOpen()
{
    return m_file != NULL;
}

const char* FileVideoStream::GetName()
{
    return m_path.GetName().CStr();
}

void FileVideoStream::GetError(DecoderError& error) const
{
    error = DecoderError();
}

unsigned int FileVideoStream::Unk40(int)
{
    return 12000000;
}

unsigned int FileVideoStream::Unk44(int)
{
    return 12000000;
}

long long FileVideoStream::GetSize()
{
    return m_size;
}

}  // namespace engine
