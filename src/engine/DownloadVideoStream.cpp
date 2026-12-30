#include "DownloadVideoStream.h"

#include "Engine.h"
#include "VideoFileError.h"

#include <algorithm>

namespace engine {

using videodecoder::DecoderError;

DownloadVideoStream::DownloadVideoStream(const VideoName& url)
    : m_size(0), m_file(NULL), m_isStopped(0), m_failures(0), m_left(0), m_url(url)
{
}

DownloadVideoStream::~DownloadVideoStream()
{
}

void DownloadVideoStream::Release()
{
    delete this;
}

int DownloadVideoStream::Open()
{
    bbool isOpen = 0;
    if (!m_file)
    {
        FileError error;
        m_file = GetFileServer()->Download(m_url, FileMode_Read, &m_isStopped, &error, 1);
        if (m_file)
        {
            m_size = m_file->GetSize();
            m_left = m_size;
        }
        else
            SetError(m_error, error);
        isOpen = m_file != NULL;
    }
    return isOpen;
}

void DownloadVideoStream::Close()
{
    if (m_file)
    {
        GetFileServer()->Close(m_file);
        m_file = NULL;
        m_size = 0;
        m_left = 0;
    }
}

bool DownloadVideoStream::Read(void* data, long long size, long long* read)
{
    if (m_file && m_failures < c_maxFailures && !m_isStopped)
    {
        u32 done = 0;
        bbool ok = m_file->Read(data, size, &done);
        if (read)
            *read = done;
        m_left = std::max<s64>(0, m_left - done);
        if (!ok)
            CountFailure();
        return ok && done == static_cast<u32>(size);
    }
    return false;
}

bool DownloadVideoStream::Seek(long long position)
{
    if (m_file)
    {
        m_file->Seek(position, SeekOrigin_Begin);
        return true;
    }
    return false;
}

int DownloadVideoStream::IsOpen()
{
    return m_file != NULL;
}

const char* DownloadVideoStream::GetName()
{
    return m_url.CStr();
}

void DownloadVideoStream::Unk34()
{
    m_isStopped = 1;
    if (m_file)
        m_file->Stop();
}

bool DownloadVideoStream::Unk38()
{
    return m_file != NULL;
}

unsigned long long DownloadVideoStream::Unk3C()
{
    return m_left;
}

unsigned int DownloadVideoStream::Unk40(int unk)
{
    if (m_file)
        return m_file->GetSpeed(static_cast<u32>(unk));
    return 0;
}

unsigned int DownloadVideoStream::Unk44(int unk)
{
    if (m_file)
        return m_file->GetLastSpeed(static_cast<u32>(unk));
    return 0;
}

void DownloadVideoStream::GetError(DecoderError& error) const
{
    if (m_file)
        SetError(error, m_file->GetError());
    else
        error = m_error;
}

void DownloadVideoStream::CountFailure()
{
    DecoderError error;
    GetError(error);
    if (error.m_code)
        ++m_failures;
    else
        m_failures = 0;
}

long long DownloadVideoStream::GetSize()
{
    return m_size;
}

}  // namespace engine
