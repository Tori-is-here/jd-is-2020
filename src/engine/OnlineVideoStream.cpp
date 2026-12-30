#include "OnlineVideoStream.h"

#include "Engine.h"
#include "VideoFileError.h"
#include "VideoSystem.h"

#include <algorithm>

namespace engine {

using videodecoder::DecoderError;

OnlineVideoStream::OnlineVideoStream(const VideoName& url) : m_size(0), m_file(NULL), m_isStopped(0), m_url(url) {}

OnlineVideoStream::~OnlineVideoStream()
{
}

void OnlineVideoStream::Release()
{
    delete this;
}

int OnlineVideoStream::Open()
{
    bbool isOpen = 0;
    if (!m_file)
    {
        FileError error;
        m_file = GetFileServer()->OpenOnline(m_url, FileMode_Read, &m_isStopped, &error);
        if (m_file)
        {
            // Waits for the first part
            u64 size = m_file->GetSize();
            m_size = size;
            u64 wanted = std::min<u64>(size, GetDefaultReadSize());
            while (!m_isStopped && m_file->GetStoredSize() < wanted)
                Sleep(10);
        }
        else
            SetError(m_error, error);
        isOpen = m_file && !m_isStopped;
    }
    return isOpen;
}

void OnlineVideoStream::Close()
{
    if (m_file)
    {
        GetFileServer()->Close(m_file);
        m_file = NULL;
        m_size = 0;
    }
}

bool OnlineVideoStream::Read(void* data, long long size, long long* read)
{
    if (m_file)
    {
        u32 done = 0;
        bbool ok = m_file->Read(data, size, &done);
        if (read)
            *read = done;
        return ok && done == static_cast<u32>(size);
    }
    return false;
}

bool OnlineVideoStream::Seek(long long position)
{
    if (m_file)
    {
        m_file->Seek(position, SeekOrigin_Begin);
        return true;
    }
    return false;
}

int OnlineVideoStream::IsOpen()
{
    return m_file != NULL;
}

const char* OnlineVideoStream::GetName()
{
    return m_url.CStr();
}

bool OnlineVideoStream::Unk38()
{
    if (m_file)
        return m_size != m_file->GetStoredSize();
    return false;
}

unsigned long long OnlineVideoStream::Unk3C()
{
    if (m_file)
        return m_size - m_file->GetStoredSize();
    return 0;
}

unsigned int OnlineVideoStream::Unk40(int unk)
{
    if (m_file)
        return m_file->GetSpeed(static_cast<u32>(unk));
    return 0;
}

unsigned int OnlineVideoStream::Unk44(int unk)
{
    if (m_file)
        return m_file->GetLastSpeed(static_cast<u32>(unk));
    return 0;
}

void OnlineVideoStream::GetError(DecoderError& error) const
{
    if (m_file)
        SetError(error, m_file->GetError());
    else
        error = m_error;
}

void OnlineVideoStream::Unk34()
{
    m_isStopped = 1;
}

long long OnlineVideoStream::GetSize()
{
    return m_size;
}

}  // namespace engine
