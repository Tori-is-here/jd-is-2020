#include "LoadedVideoStream.h"

#include "Engine.h"
#include "File.h"
#include "Memory.h"
#include "../videodecoder/FBuff.h"

#include <algorithm>

namespace engine {

using videodecoder::DecoderError;
using videodecoder::FBuff;

LoadedVideoStream::LoadedVideoStream(const Path& path) : m_position(0), m_size(0), m_data(NULL), m_isOpen(0), m_path(path) {}

LoadedVideoStream::~LoadedVideoStream()
{
}

void LoadedVideoStream::Release()
{
    delete this;
}

int LoadedVideoStream::Open()
{
    bbool isOpen = 0;
    if (!m_isOpen)
    {
        BaseFile* file = GetFileServer()->Open(m_path, FileMode_Read);
        if (file)
        {
            u32 size = file->GetSize();
            m_data = AllocateAligned(size, 64, MemoryId_Video, 0);
            if (m_data)
            {
                m_size = 0;
                u32 done = 0;
                file->Read(m_data, size, &done);
                m_size = done;
                m_isOpen = isOpen = done != 0;
                m_position = 0;
            }
            GetFileServer()->Close(file);
        }
    }
    return isOpen;
}

void LoadedVideoStream::Close()
{
    if (m_data)
    {
        FreeAligned(m_data);
        m_data = NULL;
        m_size = 0;
        m_position = 0;
    }
    m_isOpen = 0;
}

bool LoadedVideoStream::Read(void* data, long long size, long long* read)
{
    bool ok = false;
    if (m_isOpen)
    {
        u32 count = std::min<s64>(size, m_size - m_position);
        CopyMemory(data, static_cast<u8*>(m_data) + static_cast<u32>(m_position), count);
        if (read)
            *read = count;
        m_position += count;
        ok = true;
    }
    return ok;
}

bool LoadedVideoStream::Seek(long long position)
{
    m_position = position;
    return true;
}

int LoadedVideoStream::IsOpen()
{
    return m_isOpen != 0;
}

const char* LoadedVideoStream::GetName()
{
    return m_path.GetName().CStr();
}

bool LoadedVideoStream::ReadBuffer(long long size, FBuff** buffer)
{
    u32 count = std::min<s64>(size, m_size - m_position);
    FBuff* x = FBuff::Create(static_cast<u8*>(m_data) + static_cast<u32>(m_position), count, NULL);
    *buffer = x;
    return x != NULL;
}

void LoadedVideoStream::GetError(DecoderError& error) const
{
    error = DecoderError();
}

unsigned int LoadedVideoStream::Unk40(int)
{
    return 24000000;
}

unsigned int LoadedVideoStream::Unk44(int)
{
    return 24000000;
}

long long LoadedVideoStream::GetSize()
{
    return m_size;
}

}  // namespace engine
