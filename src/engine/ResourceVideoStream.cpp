#include "ResourceVideoStream.h"

#include "Engine.h"
#include "Memory.h"
#include "ResourceKey.h"
#include "../videodecoder/FBuff.h"

#include <algorithm>

namespace engine {

using videodecoder::DecoderError;
using videodecoder::FBuff;

// A file on the internet that is a resource
class VideoResource {
public:
    const u8* GetData() const { return m_data.size() ? &m_data[0] : NULL; }

    u8 m_unk0[0x48];
    bbool m_isLoaded;
    u8 m_unk4C[8];
    Vector<u8> m_data;
};

ResourceVideoStream::ResourceVideoStream(const VideoName& url) : m_position(0), m_size(0), m_isStopped(0), m_url(url) {}

ResourceVideoStream::~ResourceVideoStream()
{
}

void ResourceVideoStream::Release()
{
    delete this;
}

int ResourceVideoStream::Open()
{
    bbool isOpen = 0;
    const VideoName& url = m_url;
    m_resource = GetResources()->GetReference(
        ResourceType_VideoHttp, ResourceKey(url));
    if (m_resource.IsValid())
    {
        GetResources()->StartLoading(m_resource);
        VideoResource* resource = GetResource();
        while (!m_isStopped && !resource->m_isLoaded)
            Sleep(10);
        m_size = resource->m_data.size();
        isOpen = !m_isStopped;
    }
    return isOpen;
}

void ResourceVideoStream::Close()
{
    if (m_resource.IsValid())
    {
        GetResources()->StopLoading(m_resource);
        GetResources()->ReleaseReference(m_resource);
        m_resource.Clear();
        m_size = 0;
    }
}

bool ResourceVideoStream::Read(void* data, long long size, long long* read)
{
    bool ok = false;
    if (IsOpen())
    {
        u32 count = std::min<s64>(size, m_size - m_position);
        CopyMemory(data, GetResource()->GetData() + static_cast<u32>(m_position), count);
        if (read)
            *read = count;
        m_position += count;
        ok = true;
    }
    return ok;
}

bool ResourceVideoStream::Seek(long long position)
{
    m_position = position;
    return true;
}

int ResourceVideoStream::IsOpen()
{
    return m_resource.IsValid() == 1;
}

const char* ResourceVideoStream::GetName()
{
    return m_url.CStr();
}

bool ResourceVideoStream::ReadBuffer(long long size, FBuff** buffer)
{
    u32 count = std::min<s64>(size, m_size - m_position);
    FBuff* x = FBuff::Create(const_cast<u8*>(GetResource()->GetData()) + static_cast<u32>(m_position), count, NULL);
    *buffer = x;
    return x != NULL;
}

VideoResource* ResourceVideoStream::GetResource() const
{
    if (m_resource.IsValid())
        return reinterpret_cast<VideoResource*>(m_resource.Get());
    return NULL;
}

void ResourceVideoStream::Unk34()
{
    m_isStopped = 1;
}

void ResourceVideoStream::GetError(DecoderError& error) const
{
    error = DecoderError();
}

unsigned int ResourceVideoStream::Unk40(int)
{
    return 24000000;
}

unsigned int ResourceVideoStream::Unk44(int)
{
    return 24000000;
}

long long ResourceVideoStream::GetSize()
{
    return m_size;
}

}  // namespace engine
