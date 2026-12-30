#ifndef ENGINE_RESOURCE_VIDEO_STREAM_H
#define ENGINE_RESOURCE_VIDEO_STREAM_H

#include "TextureReference.h"
#include "VideoName.h"
#include "../videodecoder/InStream.h"

namespace engine {

class VideoResource;

// Reads a file on the internet that is loaded like the other resources
class ResourceVideoStream : public videodecoder::InStream {
public:
    ResourceVideoStream(const VideoName& url);

    virtual void Release();
    virtual int Open();
    virtual void Close();
    virtual int IsOpen();
    virtual long long GetSize();
    virtual bool Seek(long long position);
    virtual bool Read(void* data, long long size, long long* read);
    virtual const char* GetName();
    virtual bool HasBuffers() { return true; }
    virtual bool ReadBuffer(long long size, videodecoder::FBuff** buffer);
    virtual bool IsAsync() { return true; }
    virtual void Unk34();
    virtual bool Unk38() { return false; }
    virtual unsigned long long Unk3C() { return 0; }
    virtual unsigned int Unk40(int unk);
    virtual unsigned int Unk44(int unk);
    virtual bool IsAdaptive() { return false; }
    virtual void GetError(videodecoder::DecoderError& error) const;

protected:
    virtual ~ResourceVideoStream();

private:
    VideoResource* GetResource() const;

    s64 m_position;
    s64 m_size;
    TextureReference m_resource;
    bbool m_isStopped;
    VideoName m_url;
};

}  // namespace engine

#endif  // ENGINE_RESOURCE_VIDEO_STREAM_H
