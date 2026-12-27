#ifndef VIDEODECODER_DECODER_WEBM_MKVREADERCACHELINEPOOL_H
#define VIDEODECODER_DECODER_WEBM_MKVREADERCACHELINEPOOL_H

#include "Decoder_WebM_Streamer.h"
#include "ForEach.h"
#include "Memory.h"
#include "Params.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace videodecoder {

typedef std::pair<void*, unsigned int> CacheBuffer;







// The memory for the lines of a cache whose lines all have the same size
struct CacheBufferAllocator {
    static CacheBuffer Allocate(unsigned int size) { return CacheBuffer(Alloc(size, 64, __FILE__, __LINE__, MemoryTag_Buffer), size); }




    static void Release(void* data) { Free(data, __FILE__, __LINE__); }

    static CacheBuffer UpdateLineBuffer(unsigned int, void* data, unsigned int oldSize) { return CacheBuffer(data, oldSize); }
};

// The memory for the lines of a cache whose lines are as big as what is read
struct AdaptiveCacheBufferAllocator {
    static CacheBuffer Allocate(unsigned int) { return CacheBuffer(NULL, 0u); }




    static CacheBuffer UpdateLineBuffer(unsigned int size, void* data, unsigned int oldSize)
    {
        if (oldSize != size)
        {
            Release(data);
            void* buffer = Alloc(size, 64, __FILE__, __LINE__, MemoryTag_Buffer);
            DECODER_ASSERT(buffer, "Failed to allocate a read buffer with size %u", size);
            return CacheBuffer(buffer, size);
        }
        return CacheBuffer(data, oldSize);
    }
    static void Release(void* data) { Free(data, __FILE__, __LINE__); }
};

inline bool IsPowerOfTwo(unsigned int x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

inline long long AlignDown(long long x, long long alignment)
{
    return x & ~(alignment - 1);
}

// A part of the file that is in memory, or on its way there
struct Decoder_WebM_MkvReaderCacheLine {
    Decoder_WebM_MkvReaderCacheLine() : m_position(-1), m_request(NULL) {}

    long long GetSize() const
    {
        if (m_request)
            return m_request->m_size;
        if (m_buffer)
            return m_buffer->GetSize();
        return 0;
    }
    bool IsLoaded() const { return m_buffer && !m_request; }
    bool IsFree() const { return m_position == -1; }
    bool HasPointer(const void* p) const
    {
        return m_buffer->GetData() <= p && p < static_cast<char*>(m_buffer->GetData()) + m_buffer->GetSize();
    }
    bool Contains(long long position) const { return m_position <= position && position < m_position + GetSize(); }
    bool Contains(long long position, long long size) const
    {
        return m_position <= position && position + size <= m_position + GetSize();
    }

    FBuffPtr m_buffer;
    long long m_position;
    Decoder_WebM_ReadRequest* m_request;
};

inline bool CompareCacheLines(const Decoder_WebM_MkvReaderCacheLine* a, const Decoder_WebM_MkvReaderCacheLine* b)
{
    return a->m_position < b->m_position;
}



























template <class BufferAllocator>
struct DeleteCacheLine {
    DeleteCacheLine(bool ownsBuffers) : m_ownsBuffers(ownsBuffers) {}
    void operator()(Decoder_WebM_MkvReaderCacheLine* line) const
    {
        if (m_ownsBuffers)
            BufferAllocator::Release(line->m_buffer->GetData());
        Delete(line, __FILE__, __LINE__);
    }

    bool m_ownsBuffers;
};



// The lines of a cache, sorted by position, and the ones that are free
template <class BufferAllocator>
class Decoder_WebM_MkvReaderCacheLinePool {
public:
    typedef Decoder_WebM_MkvReaderCacheLine Line;
    typedef std::vector<Line*, Allocator<Line*, MemoryTag_Buffer> > Lines;
    typedef typename Lines::iterator iterator;
    typedef typename Lines::const_iterator const_iterator;

    Decoder_WebM_MkvReaderCacheLinePool() : m_locked(NULL), m_lineCount(0), m_lineSize(0), m_ownsBuffers(false) {}

    bool Init(const DecoderConfig& _config, bool ownsBuffers)
    {
        DECODER_ASSERT(IsPowerOfTwo(_config.m_loadBuffering.m_bufferSize), "_config.m_loadBuffering.m_bufferSize must be a power of two");
        m_lineCount = _config.m_loadBuffering.m_bufferCount;
        m_lineSize = _config.m_loadBuffering.m_bufferSize;
        m_ownsBuffers = ownsBuffers;
        Reserve(m_lines, m_lineCount);
        Reserve(m_free, m_lineCount);
        for (unsigned int i = 0; i < m_lineCount; ++i)
        {



            Line* line = new (Alloc(sizeof(Line), GetDefaultAlignment(), __FILE__, __LINE__, MemoryTag_Buffer)) Line;
            if (m_ownsBuffers)
            {
                CacheBuffer buffer = BufferAllocator::Allocate(m_lineSize);
                line->m_buffer = FBuff::Create(buffer.first, buffer.second, NULL);
            }
            m_free.push_back(line);
        }
        return true;
    }

    void Shutdown()
    {
        m_locked = NULL;
        ForEach(m_lines, DeleteCacheLine<BufferAllocator>(m_ownsBuffers));
        m_lines.clear();
        ForEach(m_free, DeleteCacheLine<BufferAllocator>(m_ownsBuffers));
        m_free.clear();
    }






    Line* ReserveLine(long long position, long long size)
    {
        Line* line = m_free.back();
        m_free.pop_back();
        line->m_position = position;
        if (m_ownsBuffers)
        {
            DECODER_ASSERT(line->m_buffer, "Line does not contain a memory buffer!");
            void* data = line->m_buffer->GetData();
            CacheBuffer buffer = BufferAllocator::UpdateLineBuffer(size, data, line->m_buffer->GetSize());
            line->m_buffer->Set(buffer.first, buffer.second);
        }
        iterator i = std::lower_bound(m_lines.begin(), m_lines.end(), line, CompareCacheLines);
        m_lines.insert(i, line);
        return line;
    }

    void FreeLine(Line* line)
    {
        if (!m_ownsBuffers)
            line->m_buffer.Reset();
        line->m_position = -1;
        if (line->m_request)
            line->m_request->m_discarded = true;
        line->m_request = NULL;
        m_free.push_back(line);
    }


    void GetLineCounts(int& total, int& loaded) const
    {
        total = m_lineCount;
        loaded = 0;
        for (const_iterator i = m_lines.begin(), end = m_lines.end(); i != end; ++i)
            if (!(*i)->m_request)
                ++loaded;
    }

    bool IsLoaded(long long position, long long size, long long end) const
    {
        long long remaining = size;
        long long current = position;
        while (remaining > 0 && current < end)
        {
            std::pair<const_iterator, bool> found = FindLine(current);
            if (!found.second || !(*found.first)->Contains(current) || !(*found.first)->IsLoaded())
                break;
            long long offset = current - (*found.first)->m_position;
            long long available = (*found.first)->m_buffer->GetSize() - offset;
            unsigned int count = std::min(remaining, available);
            remaining -= count;
            current += count;
        }
        return remaining == 0;
    }

    void LockLine(Line* _line)
    {
        if (m_locked)
            DECODER_ERROR("Calling LockLine() but UnlockLine() was not called!");
        DECODER_ASSERT(_line, "Invalid input parameter, _line is expected to exist!");
        m_locked = _line;
    }


    void UnlockLine()
    {
        DECODER_ASSERT(m_locked, "Calling UnlockLine() but LockLine() was never called!");
        m_locked = NULL;
    }

    void DiscardLine(const iterator& i)
    {
        iterator position = i;
        Line* line = *position;
        m_lines.erase(position);
        FreeLine(line);
    }

    template <class P>
    void DiscardLinesIf(P predicate)
    {
        iterator i = m_lines.begin();
        iterator end = m_lines.end();
        iterator out = i;
        for (; i != end; ++i)
        {
            if (predicate(*i))
            {
                if (*i != m_locked)
                {
                    FreeLine(*i);
                    continue;
                }
            }
            *out++ = *i;
        }
        m_lines.erase(out, m_lines.end());
    }

    std::pair<iterator, bool> FindLine(Decoder_WebM_ReadRequest* request)
    {
        iterator i = m_lines.begin();
        iterator end = m_lines.end();
        for (; i != end; ++i)
        {
            if ((*i)->m_request == request)
                break;
        }
        return std::pair<iterator, bool>(i, i != end);
    }

    // The line with a position, or the first one after it
    std::pair<const_iterator, bool> FindLine(long long position) const
    {
        const_iterator i = m_lines.begin();
        const_iterator end = m_lines.end();
        for (; i != end; ++i)
        {
            long long lineBegin = (*i)->m_position;
            long long lineEnd = lineBegin + (*i)->GetSize();
            bool isInside = lineBegin <= position && position < lineEnd;
            bool isBefore = position < lineBegin;
            if (isInside)
                break;
            if (isBefore)
                break;
        }
        return std::pair<const_iterator, bool>(i, i != end);
    }

    Line* GetLockedLine() const { return m_locked; }
    bool HasFreeLine() const { return !m_free.empty(); }
    bool OwnsBuffers() const { return m_ownsBuffers; }
    unsigned int GetLineCount() const { return m_lineCount; }
    unsigned int GetLineSize() const { return m_lineSize; }

private:
    Lines m_lines;
    Lines m_free;
    Line* m_locked;
    unsigned int m_lineCount;
    unsigned int m_lineSize;
    bool m_ownsBuffers;
};

}  // namespace videodecoder

#endif
