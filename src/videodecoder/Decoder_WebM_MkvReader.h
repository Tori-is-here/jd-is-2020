#ifndef VIDEODECODER_DECODER_WEBM_MKVREADER_H
#define VIDEODECODER_DECODER_WEBM_MKVREADER_H

#include "InStream.h"
#include "Log.h"
#include "Params.h"
#include "mkvparser.hpp"

namespace videodecoder {

// What the reader returns
const int MkvReaderResult_Ok = 0;
const int MkvReaderResult_NotOpen = -1;
const int MkvReaderResult_InvalidParameter = -2;
const int MkvReaderResult_OpenFailed = -3;
const int MkvReaderResult_ReadFailed = -5;
const int MkvReaderResult_CacheFailed = -6;

// Lets the WebM library read a file through a cache
template <class Cache>
class MkvReader : public mkvparser::IMkvReader {
public:
    MkvReader(Cache* cache) : m_stream(NULL), m_size(0), m_cache(cache) {}

    virtual int Read(long long position, long size, unsigned char* data)
    {
        if (!m_stream)
            return MkvReaderResult_NotOpen;
        if (position < 0 || size < 0 || position >= m_size)
            return MkvReaderResult_InvalidParameter;
        if (size == 0)
            return MkvReaderResult_Ok;
        return m_cache->Read(position, data, size) ? MkvReaderResult_Ok : MkvReaderResult_ReadFailed;
    }

    virtual int Length(long long* total, long long* available)
    {
        if (!m_stream)
            return MkvReaderResult_NotOpen;
        if (total)
            *total = m_size;
        if (available)
            *available = m_size;
        return MkvReaderResult_Ok;
    }

    virtual long Map(long long position, long size, const unsigned char*& data)
    {
        if (!m_stream)
            return MkvReaderResult_NotOpen;
        if (position < 0 || size < 0 || position >= m_size)
            return MkvReaderResult_InvalidParameter;
        if (size == 0)
        {
            data = NULL;
            return MkvReaderResult_Ok;
        }
        return m_cache->LockRead(position, &data, size) ? MkvReaderResult_Ok : MkvReaderResult_ReadFailed;
    }

    virtual long Unmap(const unsigned char* data)
    {
        if (!m_stream)
            return MkvReaderResult_NotOpen;
        return m_cache->UnLockRead(data) ? MkvReaderResult_Ok : MkvReaderResult_ReadFailed;
    }



























































    int Init(InStream* _inStream, const DecoderConfig& config)
    {
        if (!_inStream)
        {
            DECODER_LOG(LogLevel_Low, "Invalid parameter (_inStream) when calling MkvReader::Init() (_inStream == 0)!");
            return MkvReaderResult_InvalidParameter;
        }


        if (_inStream->IsOpen())
        {
            DECODER_LOG(LogLevel_Low, "Invalid parameter (_inStream) when calling MkvReader::Init() (file %s already opened)!", _inStream->GetName());
            return MkvReaderResult_InvalidParameter;
        }
        m_stream = _inStream;


        if (!_inStream->Open())
        {
            DECODER_LOG(LogLevel_High, "Cannot open file %s in MkvReader::Init()!", _inStream->GetName());
            return MkvReaderResult_OpenFailed;
        }
        m_size = m_stream->GetSize();

        if (!m_cache->Init(_inStream, config))
        {
            DECODER_LOG(LogLevel_Low, "Cache init failed!");
            return MkvReaderResult_CacheFailed;
        }
        return MkvReaderResult_Ok;
    }

    void Shutdown()
    {
        m_cache->Shutdown();
        if (m_stream)
        {
            m_stream->Close();
            m_stream = NULL;
        }
    }

    const char* GetName() const { return m_stream ? m_stream->GetName() : ""; }

private:
    InStream* m_stream;
    long long m_size;
    Cache* m_cache;
};

}  // namespace videodecoder

#endif
