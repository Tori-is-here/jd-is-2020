#ifndef ENGINE_DOWNLOAD_VIDEO_STREAM_H
#define ENGINE_DOWNLOAD_VIDEO_STREAM_H

#include "VideoName.h"
#include "../videodecoder/InStream.h"

namespace engine {

class DownloadFile;

// Reads a file on the internet, one part after the other
class DownloadVideoStream : public videodecoder::InStream {
public:
    DownloadVideoStream(const VideoName& url);

    virtual void Release();
    virtual int Open();
    virtual void Close();
    virtual int IsOpen();
    virtual long long GetSize();
    virtual bool Seek(long long position);
    virtual bool Read(void* data, long long size, long long* read);
    virtual const char* GetName();
    virtual bool HasBuffers() { return false; }
    virtual bool ReadBuffer(long long size, videodecoder::FBuff** buffer) { return false; }
    virtual bool IsAsync() { return false; }
    virtual void Unk34();
    virtual bool Unk38();
    virtual unsigned long long Unk3C();
    virtual unsigned int Unk40(int unk);
    virtual unsigned int Unk44(int unk);
    virtual bool IsAdaptive() { return false; }
    virtual void GetError(videodecoder::DecoderError& error) const;

protected:
    virtual ~DownloadVideoStream();

private:
    static const u32 c_maxFailures = 2;

    void CountFailure();

    u64 m_size;
    DownloadFile* m_file;
    bbool m_isStopped;
    u32 m_failures;  // one after the other
    videodecoder::DecoderError m_error;
    s64 m_left;
    VideoName m_url;
};

}  // namespace engine

#endif  // ENGINE_DOWNLOAD_VIDEO_STREAM_H
