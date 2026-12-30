#include "CacheVideoStream.h"

#include "FileCache.h"

namespace engine {

using videodecoder::DecoderError;

CacheVideoStream::CacheVideoStream(const Path& path) : m_position(0), m_size(0), m_file(NULL), m_path(path) {}

CacheVideoStream::~CacheVideoStream()
{
}

void CacheVideoStream::Release()
{
    delete this;
}

int CacheVideoStream::Open()
{
    bbool isOpen = 0;
    if (!m_file)
    {
        m_file = FileCache::s_instance->OpenToRead(m_path);
        if (m_file)
            m_size = m_file->GetSize();
        isOpen = m_file != NULL;
    }
    return isOpen;
}

void CacheVideoStream::Close()
{
    if (m_file)
    {
        FileCache::s_instance->Close(m_file);
        m_file = NULL;
        m_size = 0;
    }
}

bool CacheVideoStream::Read(void* data, long long size, long long* read)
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

bool CacheVideoStream::Seek(long long position)
{
    if (m_file)
    {
        m_file->SeekRead(position, SeekOrigin_Begin);
        return true;
    }
    return false;
}

int CacheVideoStream::IsOpen()
{
    return m_file != NULL;
}

const char* CacheVideoStream::GetName()
{
    return m_path.GetName().CStr();
}

void CacheVideoStream::GetError(DecoderError& error) const
{
    error = DecoderError();
}

unsigned int CacheVideoStream::Unk40(int)
{
    return 12000000;
}

unsigned int CacheVideoStream::Unk44(int)
{
    return 12000000;
}

long long CacheVideoStream::GetSize()
{
    return m_size;
}

}  // namespace engine
