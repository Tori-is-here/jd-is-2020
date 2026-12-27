#include "Decoder_WebM_MkvReaderCache.h"
#include "Thread.h"

#include <functional>

namespace videodecoder {








Decoder_WebM_MkvReaderCache::Decoder_WebM_MkvReaderCache()
    : m_streamer(new (Alloc(sizeof(Decoder_WebM_Streamer), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Cache)) Decoder_WebM_Streamer),
      m_stream(NULL), m_size(0), m_position(0), m_line(NULL), m_lockBuffer(NULL), m_keepSize(0), m_readAhead(false)
{
}







Decoder_WebM_MkvReaderCache::~Decoder_WebM_MkvReaderCache()
{
    Delete(m_streamer, __FILE__, __LINE__);
    m_streamer = NULL;
}






bool Decoder_WebM_MkvReaderCache::Init(InStream* stream, const DecoderConfig& config)
{
    m_keepSize = 256;
    m_stream = stream;
    m_size = m_stream->GetSize();
    if (!m_pool.Init<CacheBufferAllocator>(config, !m_stream->HasBuffers()))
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
    if (!m_streamer->Init(useThread, config.m_loadBuffering.m_priority))
    {


        DECODER_LOG(LogLevel_Low, "Streamer init failed!");
        return false;
    }
    return true;
}



void Decoder_WebM_MkvReaderCache::Shutdown()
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
    CacheStatsPrint(m_stats);
}

void Decoder_WebM_MkvReaderCache::SetPosition(long long position)
{
    m_position = position;
    Update();
}

void Decoder_WebM_MkvReaderCache::Update()
{
    if (m_stream)
    {
        DiscardLines();
        ProcessFinishedReads();
        LaunchReads();
        m_streamer->Update();
    }
}





bool Decoder_WebM_MkvReaderCache::DiscardLinePredicate(Line* line)
{
    DECODER_ASSERT(line->m_buffer || line->m_request, "Line should be either loaded or being loaded!");
    long long size = line->GetSize();
    long long begin = m_position - m_keepSize;
    bool isBehind = line->m_position + size < begin;
    bool isAhead = m_position + (int)(m_pool.GetLineSize() * (m_pool.GetLineCount() - 1)) < line->m_position;
    bool discard = isBehind || isAhead;
    if (discard) {
        m_stats.m_backDiscards += isBehind ? 1 : 0;
        m_stats.m_frontDiscards += isAhead ? 1 : 0;
    }
    return discard;
}


void Decoder_WebM_MkvReaderCache::DiscardLines() {
    m_pool.DiscardLinesIf(std::bind1st(std::mem_fun(&Decoder_WebM_MkvReaderCache::DiscardLinePredicate), this));
}





void Decoder_WebM_MkvReaderCache::ProcessFinishedReads() {
    while (!m_streamer->IsFinishedQueueEmpty()) {
        Request* request = m_streamer->PopFinishedRequest();
        DECODER_ASSERT(request, "Invalid request popped from the finished request queue!");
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
                    m_pool.DiscardLine(found.first);
            }
        }
        m_requests.erase(std::remove(m_requests.begin(), m_requests.end(), request), m_requests.end());
        m_freeRequests.push_back(request);
    }
}









void Decoder_WebM_MkvReaderCache::LaunchRead(long long position, long long size)
{
    DECODER_ASSERT(m_pool.HasFreeLine(), "There should be empty cache lines!");
    DECODER_ASSERT(!m_freeRequests.empty(), "Unable to launch new read requests! Max line count bigger than max request count!");

    Request* request = m_freeRequests.back();
    m_freeRequests.pop_back();
    request->m_position = position;
    request->m_size = size;
    request->m_discarded = false;
    request->m_failed = false;
    request->m_stream = m_stream;






    Line* line = m_pool.ReserveLine<CacheBufferAllocator>(position, size);
    line->m_request = request;
    if (m_pool.OwnsBuffers())
        request->m_buffer = line->m_buffer;
    else
    {
        DECODER_ASSERT(!bool(line->m_buffer), "Line contains a memory buffer (should be empty)!");
        DECODER_ASSERT(!bool(request->m_buffer), "Request contains a memory buffer (should be empty)!");
    }

    DECODER_ASSERT(!m_streamer->IsRequestQueueFull(), "Streamer's read request full! Request max count > RequestQueueCapacity!");
    m_streamer->PushRequest(request);
    m_requests.push_back(request);
    ++m_stats.m_loadRequests;
}

// Reads the part of the file at a position if it isn't there, and returns the
// position after it
long long Decoder_WebM_MkvReaderCache::LaunchReads(long long position)
{
    std::pair<LinePool::const_iterator, bool> found = m_pool.FindLine(position);
    if (found.second)
    {
        Line* line = *found.first;
        if (!line->Contains(position))
        {
            long long start = AlignDown(position, m_pool.GetLineSize());
            long long left = line->m_position - start;
            while (left > 0 && m_pool.HasFreeLine() && !m_freeRequests.empty())
            {
                long long size = std::min<long long>(m_pool.GetLineSize(), left);
                LaunchRead(start, size);
                start += size;
                left -= size;
            }
            return start;
        }
        return line->m_position + line->GetSize();
    }

    long long start = AlignDown(position, m_pool.GetLineSize());
    while (m_pool.HasFreeLine() && !m_freeRequests.empty() && start < m_size)
    {
        LaunchRead(start, m_pool.GetLineSize());
        if (!m_readAhead)
            break;
        start += m_pool.GetLineSize();
    }
    return start;
}

void Decoder_WebM_MkvReaderCache::LaunchReads()
{
    long long position = m_position;
    while (m_pool.HasFreeLine() && !m_freeRequests.empty() && position < m_size)
    {
        position = LaunchReads(position);
        if (!m_readAhead)
            break;
    }
}

// Waits for data that isn't there yet, and copies it
bool Decoder_WebM_MkvReaderCache::HeavyRead(long long position, void* data, long long size)
{
    long long current = position;
    long long remaining = size;
    unsigned char* out = static_cast<unsigned char*>(data);
    long long missed = -1;
    int tries = 1000;
    while (remaining > 0 && current < m_size && tries != 0)
    {
        std::pair<LinePool::const_iterator, bool> found = m_pool.FindLine(current);
        if (found.second && (*found.first)->Contains(current) && (*found.first)->IsLoaded())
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
            {
                ++m_stats.m_cacheMisses;
                missed = current;
            }
            OnCacheMiss(current);
            --tries;
        }
    }
    m_position = current;
    return remaining == 0;
}

bool Decoder_WebM_MkvReaderCache::LockRead(long long position, const unsigned char** data, long long size)
{
    bool result;
    long long missed = -1;
    for (;;)
    {
        std::pair<LinePool::const_iterator, bool> found = m_pool.FindLine(position);
        if (found.second && (*found.first)->Contains(position) && (*found.first)->IsLoaded())
        {
            // If the data is in two lines, a copy is made
            if ((*found.first)->Contains(position, size))
            {
                m_pool.LockLine(*found.first);
                m_line = *found.first;
                *data = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + (position - m_line->m_position);
                m_position = position + size;
                result = true;
                break;
            }


























            m_lockBuffer = Alloc(size, 64, __FILE__, __LINE__, MemoryTag_Buffer);
            *data = static_cast<unsigned char*>(m_lockBuffer);
            result = Read(position, m_lockBuffer, size);
            ++m_stats.m_lineBreakLockReads;
            break;
        }

        if (missed == -1 || missed != position)
        {
            ++m_stats.m_cacheMisses;
            missed = position;
        }
        OnCacheMiss(position);
    }
    return result;
}

void Decoder_WebM_MkvReaderCache::OnCacheMiss(long long position)
{
    SetPosition(position);
    if (m_streamer->HasThread())
        SleepThread(5);
    ++m_stats.m_onCacheMissCalls;
}

}  // namespace videodecoder
