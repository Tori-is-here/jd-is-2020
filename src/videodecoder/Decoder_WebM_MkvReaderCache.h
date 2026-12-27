#ifndef VIDEODECODER_DECODER_WEBM_MKVREADERCACHE_H
#define VIDEODECODER_DECODER_WEBM_MKVREADERCACHE_H

#include "Decoder_WebM_Streamer.h"
#include "Decoder_WebM_MkvReaderCacheStats.h"
#include "Decoder_WebM_MkvReaderCacheLinePool.h"
#include "InStream.h"

#include <string.h>

namespace videodecoder {

// Reads a file ahead, and keeps the parts around the current position
class Decoder_WebM_MkvReaderCache {
public:
    Decoder_WebM_MkvReaderCache();
    ~Decoder_WebM_MkvReaderCache();

    bool Init(InStream* stream, const DecoderConfig& config);
    void Shutdown();
    void SetPosition(long long position);
    void Update();

    bool Read(long long position, void* data, long long size);

    void GetLineCounts(int& total, int& loaded) const { m_pool.GetLineCounts(total, loaded); }
    bool IsLoaded(long long position, long long size) const { return m_pool.IsLoaded(position, size, m_size); }
    long long GetPosition() const { return m_position; }

    bool IsReadingAhead() const { return m_readAhead; }
    void StartReadAhead() { m_readAhead = true; }
    void StopReadAhead() { m_readAhead = false; }

    // Gives a pointer to the data, which stays valid until it is unlocked
    bool LockRead(long long position, const unsigned char** data, long long size);

    // Returns whether the pointer came from the last LockRead()
    bool UnLockRead(const unsigned char* data);

private:
    typedef Decoder_WebM_MkvReaderCacheLinePool<CacheBufferAllocator> LinePool;
    typedef LinePool::Line Line;
    typedef Decoder_WebM_ReadRequest Request;
    typedef std::vector<Request*, Allocator<Request*, MemoryTag_Buffer> > Requests;

    bool DiscardLinePredicate(Line* line);
    void DiscardLines();
    void ProcessFinishedReads();
    void LaunchRead(long long position, long long size);
    long long LaunchReads(long long position);
    void LaunchReads();
    bool HeavyRead(long long position, void* data, long long size);
    bool HeavyLockRead(long long position, const unsigned char** data, long long size);
    void OnCacheMiss(long long position);

    Decoder_WebM_Streamer* m_streamer;
    InStream* m_stream;
    long long m_size;
    long long m_position;
    Line* m_line;
    void* m_lockBuffer;
    unsigned int m_keepSize;  // how much to keep before the current position
    bool m_readAhead;
    LinePool m_pool;
    Requests m_freeRequests;
    Requests m_requests;
    Decoder_WebM_MkvReaderCacheStats m_stats;
};

inline bool Decoder_WebM_MkvReaderCache::Read(long long position, void* data, long long size)
{
    bool result;
    if (m_line && m_line->Contains(position, size) && m_line->IsLoaded())
    {
        const unsigned char* source = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + (position - m_line->m_position);
        memcpy(data, source, size);
        m_position = position + size;
        result = true;
    }
    else
    {
        result = HeavyRead(position, data, size);
        ++m_stats.m_heavyReads;
    }
    ++m_stats.m_reads;
    return result;
}















































inline bool Decoder_WebM_MkvReaderCache::LockRead(long long position, const unsigned char** data, long long size)
{
    DECODER_ASSERT(!m_pool.GetLockedLine() && !m_lockBuffer, "2 calls to LockRead() without calling UnlockRead()!");
    bool result;
    if (m_line && m_line->Contains(position, size) && m_line->IsLoaded())
    {
        m_pool.LockLine(m_line);
        *data = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + (position - m_line->m_position);
        m_position = position + size;
        result = true;
    }
    else
    {
        result = HeavyLockRead(position, data, size);
        ++m_stats.m_heavyLockReads;
    }
    ++m_stats.m_lockReads;
    return result;
}






inline bool Decoder_WebM_MkvReaderCache::UnLockRead(const unsigned char* data)
{
    DECODER_ASSERT(m_pool.GetLockedLine() || m_lockBuffer, "Call to UnlockRead() without calling LockRead()!");
    bool result;
    Line* line = m_pool.GetLockedLine();
    if (line)
    {
        result = line->m_buffer->GetData() <= data && data < static_cast<unsigned char*>(line->m_buffer->GetData()) + line->m_buffer->GetSize();
        m_pool.UnlockLine();
    }
    else
    {

        result = data == m_lockBuffer;
        Free(m_lockBuffer, __FILE__, __LINE__);
        m_lockBuffer = NULL;
    }
    return result;
}

}  // namespace videodecoder

#endif
