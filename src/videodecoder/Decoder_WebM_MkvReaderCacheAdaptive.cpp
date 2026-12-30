#include "Decoder_WebM_MkvReaderCacheAdaptive.h"
#include "Thread.h"

#include <string.h>

namespace videodecoder {





Decoder_WebM_MkvReaderCacheAdaptive::Decoder_WebM_MkvReaderCacheAdaptive()
    : m_streamer(new (Alloc(sizeof(Decoder_WebM_Streamer), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Cache)) Decoder_WebM_Streamer),
      m_stream(NULL), m_size(0), m_line(NULL)
{
}



Decoder_WebM_MkvReaderCacheAdaptive::~Decoder_WebM_MkvReaderCacheAdaptive()
{
    Delete(m_streamer, __FILE__, __LINE__);
    m_streamer = NULL;
}



bool Decoder_WebM_MkvReaderCacheAdaptive::Init(InStream* stream, const DecoderConfig& config)
{
    m_stream = stream;
    m_size = m_stream->GetSize();
    if (!m_pool.Init(config, !m_stream->HasBuffers()))
    {
        DECODER_LOG(LogLevel_Low, "Cache line pool init failed!");
        return false;
    }




    bool useThread = !m_stream->IsAsync();
    unsigned int count = std::min(config.m_loadBuffering.m_bufferCount, Decoder_WebM_Streamer::GetRequestQueueCapacity());
    m_requests.reserve(count);
    m_freeRequests.reserve(count);
    for (unsigned int i = 0; i < count; ++i)
    {
        Request* request = new (Alloc(sizeof(Request), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Buffer)) Request;
        m_freeRequests.push_back(request);
    }


    if (!m_streamer->Init(useThread, config.m_threading.m_loadProcessor))
    {
        DECODER_LOG(LogLevel_Low, "Streamer init failed!");
        return false;
    }
    return true;
}

void Decoder_WebM_MkvReaderCacheAdaptive::Shutdown()
{
    m_streamer->Shutdown();
    m_pool.Shutdown();



    for (unsigned int i = 0; i < m_requests.size(); ++i)
        Delete(m_requests[i], __FILE__, __LINE__);
    m_requests.clear();


    for (unsigned int i = 0; i < m_freeRequests.size(); ++i)
        Delete(m_freeRequests[i], __FILE__, __LINE__);
    m_freeRequests.clear();
    m_stream = NULL;
}

bool Decoder_WebM_MkvReaderCacheAdaptive::Prefetch(long long position, unsigned int size)
{
    bool result = false;
    if (m_pool.HasFreeLine() && !m_freeRequests.empty())
    {
        LaunchRead(position, size);
        Update();
        result = true;
    }
    return result;
}

// Finds the line with a part of the file
struct IsCacheLineOf {
    IsCacheLineOf(long long position, unsigned int size) : m_position(position), m_size(size) {}

    bool operator()(const Decoder_WebM_MkvReaderCacheLine* line) const
    {
        return line->m_position == m_position && line->GetSize() == m_size;
    }

    long long m_position;
    unsigned int m_size;
};

void Decoder_WebM_MkvReaderCacheAdaptive::Discard(long long position, unsigned int size)
{
    m_pool.DiscardLinesIf(IsCacheLineOf(position, size));
    if (m_line && m_line->IsFree())
        m_line = NULL;
}

void Decoder_WebM_MkvReaderCacheAdaptive::Update()
{
    if (m_stream)
    {
        ProcessFinishedReads();
        m_streamer->Update();
    }
}



















void Decoder_WebM_MkvReaderCacheAdaptive::ProcessFinishedReads()
{
    while (!m_streamer->IsFinishedQueueEmpty())
    {
        Request* request = m_streamer->PopFinishedRequest();
        DECODER_ASSERT(request, "Invalid request popped from the finished request queue!");
        bool retry = false;
        long long position = 0;
        unsigned int size = 0;
        if (!request->m_discarded)
        {



            std::pair<LinePool::iterator, bool> found = m_pool.FindLine(request);
            DECODER_ASSERT(found.second, "Line for request must exist!");
            if (found.second)
            {
                Line* line = *found.first;
                DECODER_ASSERT(line, "Line for request must exist!");
                DECODER_ASSERT(line->m_position == request->m_position, "line and request pos does not match!");
                DECODER_ASSERT(line->m_request == request, "Line and request does not match!");
                if (!request->m_failed)
                {




                    if (!m_pool.OwnsBuffers())
                        line->m_buffer = request->m_buffer;
                    else
                        DECODER_ASSERT(line->m_buffer == request->m_buffer, "memory buffers does not match!");
                    request->m_buffer.Reset();
                    line->m_request = NULL;
                }
                else
                {
                    m_pool.DiscardLine(found.first);
                    retry = true;
                    position = request->m_position;
                    size = request->m_size;
                }
            }
        }
        m_requests.erase(std::remove(m_requests.begin(), m_requests.end(), request), m_requests.end());
        m_freeRequests.push_back(request);
        if (retry)
            LaunchRead(position, size);
    }
}











void Decoder_WebM_MkvReaderCacheAdaptive::LaunchRead(long long position, unsigned int size)
{
    DECODER_ASSERT(m_pool.HasFreeLine(), "There should be empty cache lines!");
    LaunchRead(position, size, m_pool.ReserveLine(position, size));
}




void Decoder_WebM_MkvReaderCacheAdaptive::LaunchRead(long long position, unsigned int size, Line* line)
{
    DECODER_ASSERT(!m_freeRequests.empty(), "Unable to launch new read requests! Max line count bigger than max request count!");
    Request* request = m_freeRequests.back();
    m_freeRequests.pop_back();
    request->m_position = position;
    request->m_size = size;
    request->m_discarded = false;
    request->m_failed = false;
    request->m_stream = m_stream;







    if (m_pool.OwnsBuffers())
        request->m_buffer = line->m_buffer;
    else
    {
        DECODER_ASSERT(!bool(line->m_buffer), "Line contains a memory buffer (should be empty)!");
        DECODER_ASSERT(!bool(request->m_buffer), "Request contains a memory buffer (should be empty)!");
    }
    line->m_request = request;



    DECODER_ASSERT(!m_streamer->IsRequestQueueFull(), "Streamer's read request full! Request max count > RequestQueueCapacity!");
    m_streamer->PushRequest(request);
    m_requests.push_back(request);
}














bool Decoder_WebM_MkvReaderCacheAdaptive::ReadImpl(long long position, void* data, long long size)
{
    long long current = position;
    long long remaining = size;
    unsigned char* out = static_cast<unsigned char*>(data);
    long long missed = -1;
    int tries = 1000;
    while (remaining > 0 && current < m_size && tries != 0)
    {
        std::pair<LinePool::const_iterator, bool> found = m_pool.FindLine(current);
        if (found.second && (*found.first)->Contains(current))
        {
            if ((*found.first)->IsLoaded())
            {
                m_line = *found.first;
                long long offset = current - m_line->m_position;
                long long left = m_line->m_buffer->GetSize() - offset;
                unsigned int count = std::min(remaining, left);
                const unsigned char* source = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + offset;
                memcpy(out, source, count);
                missed = -1;
                out += count;
                remaining -= count;
                current += count;
            }
            else
            {
                if (missed == -1 || missed != current)
                    missed = current;
                OnCacheMiss();
                --tries;
            }
        }
        else
        {
            DECODER_ERROR("Trying to read data which was not prefetched.");
            break;
        }
    }
    return remaining == 0;
}










bool Decoder_WebM_MkvReaderCacheAdaptive::LockReadImpl(long long position, const unsigned char** data, long long size)
{
    bool result = false;
    long long missed = -1;
    for (;;)
    {
        std::pair<LinePool::const_iterator, bool> found = m_pool.FindLine(position);
        if (found.second && (*found.first)->Contains(position))
        {
            if ((*found.first)->IsLoaded())
            {
                if ((*found.first)->Contains(position, size))
                {
                    m_pool.LockLine(*found.first);
                    m_line = *found.first;
                    *data = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + (position - m_line->m_position);
                    result = true;
                }
                else
                    DECODER_ERROR("Trying to read data over the cache line break, this is not yet supported in adaptive mode.");
                break;
            }
            if (missed == -1 || missed != position)
                missed = position;









            OnCacheMiss();
        }
        else
        {
            DECODER_ERROR("Trying to read data which was not prefetched.");
            break;
        }
    }
    return result;
}

void Decoder_WebM_MkvReaderCacheAdaptive::OnCacheMiss()
{
    Update();
    if (m_streamer->HasThread())
        SleepThread(5);
}

}  // namespace videodecoder
