#ifndef ENGINE_CACHE_VIDEO_STREAM_H
#define ENGINE_CACHE_VIDEO_STREAM_H

#include "Path.h"
#include "../videodecoder/InStream.h"

namespace engine {

class CacheFile;

// Reads a file that the game has recorded or downloaded
class CacheVideoStream : public videodecoder::InStream {
public:
    CacheVideoStream(const Path& path);

    virtual void Release();
    virtual int Open();
    virtual void Close();
    virtual int IsOpen();
    virtual __declspec(weak) long long GetSize();
    virtual bool Seek(long long position);
    virtual bool Read(void* data, long long size, long long* read);
    virtual const char* GetName();
    virtual bool HasBuffers() { return false; }
    virtual bool ReadBuffer(long long size, videodecoder::FBuff** buffer) { return false; }
    virtual bool IsAsync() { return false; }
    virtual void Unk34() {}
    virtual bool Unk38() { return false; }
    virtual unsigned long long Unk3C() { return 0; }
    virtual unsigned int Unk40(int unk);
    virtual unsigned int Unk44(int unk);
    virtual bool IsAdaptive() { return false; }
    virtual void GetError(videodecoder::DecoderError& error) const;

protected:
    virtual ~CacheVideoStream();

private:
    u64 m_position;
    u64 m_size;
    CacheFile* m_file;
    Path m_path;
};

}  // namespace engine

#endif  // ENGINE_CACHE_VIDEO_STREAM_H
