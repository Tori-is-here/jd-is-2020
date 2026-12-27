#ifndef VIDEODECODER_DECODER_WEBM_MKVREADERCACHEADAPTIVE_H
#define VIDEODECODER_DECODER_WEBM_MKVREADERCACHEADAPTIVE_H

#include "Decoder_WebM_Streamer.h"
#include "Decoder_WebM_MkvReaderCacheLinePool.h"
#include "InStream.h"

#include <string.h>

namespace videodecoder {

// Holds exactly the parts of a file that were asked for. For streams where the
// quality can change, so that nothing is read in vain.
class Decoder_WebM_MkvReaderCacheAdaptive {
public:
    Decoder_WebM_MkvReaderCacheAdaptive();
    ~Decoder_WebM_MkvReaderCacheAdaptive();

    bool Init(InStream* stream, const DecoderConfig& config);
    void Shutdown();

    // Starts to read a part of the file. Returns false if too much is being read.
    bool Prefetch(long long position, unsigned int size);
    // The part isn't needed any more
    void Discard(long long position, unsigned int size);
    void Update();

    bool IsLoaded(long long position, long long size) const { return m_pool.IsLoaded(position, size, m_size); }

    // Reads data that was prefetched
    bool Read(long long position, void* data, long long size);

    // Gives a pointer to the data, which stays valid until it is unlocked
    bool LockRead(long long position, const unsigned char** data, long long size);

    // Returns whether the pointer came from the last LockRead()
    bool UnLockRead(const unsigned char* data);

private:
    typedef Decoder_WebM_MkvReaderCacheLinePool<AdaptiveCacheBufferAllocator> LinePool;
    typedef LinePool::Line Line;
    typedef Decoder_WebM_ReadRequest Request;
    typedef std::vector<Request*, Allocator<Request*, MemoryTag_Buffer> > Requests;

    void ProcessFinishedReads();
    void LaunchRead(long long position, unsigned int size);
    void LaunchRead(long long position, unsigned int size, Line* line);
    // These wait until the data has been read
    bool ReadImpl(long long position, void* data, long long size);
    bool LockReadImpl(long long position, const unsigned char** data, long long size);
    void OnCacheMiss();

    Decoder_WebM_Streamer* m_streamer;
    InStream* m_stream;
    long long m_size;
    LinePool m_pool;
    Line* m_line;
    Requests m_freeRequests;
    Requests m_requests;
};

inline bool Decoder_WebM_MkvReaderCacheAdaptive::Read(long long position, void* data, long long size)
{
    if (m_line && m_line->Contains(position, size) && m_line->IsLoaded())
    {
        const unsigned char* source = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + (position - m_line->m_position);
        memcpy(data, source, size);
        return true;
    }
    return ReadImpl(position, data, size);
}


























inline bool Decoder_WebM_MkvReaderCacheAdaptive::LockRead(long long position, const unsigned char** data, long long size)
{
    DECODER_ASSERT(!m_pool.GetLockedLine(), "2 calls to LockRead() without calling UnlockRead()!");
    bool result;
    if (m_line && m_line->Contains(position, size) && m_line->IsLoaded())
    {
        m_pool.LockLine(m_line);
        *data = static_cast<unsigned char*>(m_line->m_buffer->GetData()) + (position - m_line->m_position);
        result = true;
    }
    else
        result = LockReadImpl(position, data, size);
    return result;
}










inline bool Decoder_WebM_MkvReaderCacheAdaptive::UnLockRead(const unsigned char* data)
{
    DECODER_ASSERT(m_pool.GetLockedLine(), "Call to UnlockRead() without calling LockRead()!");
    bool result = false;
    Line* line = m_pool.GetLockedLine();
    if (line)
    {
        result = line->m_buffer->GetData() <= data && data < static_cast<unsigned char*>(line->m_buffer->GetData()) + line->m_buffer->GetSize();
        m_pool.UnlockLine();
    }
    return result;
}

}  // namespace videodecoder

#endif
