#ifndef ENGINE_LOADED_VIDEO_STREAM_H
#define ENGINE_LOADED_VIDEO_STREAM_H

#include "Path.h"
#include "../videodecoder/InStream.h"

namespace engine {

// Loads a whole file of the game first
class LoadedVideoStream : public videodecoder::InStream {
public:
    LoadedVideoStream(const Path& path);

    virtual void Release();
    virtual int Open();
    virtual void Close();
    virtual int IsOpen();
    virtual __declspec(weak) long long GetSize();
    virtual bool Seek(long long position);
    virtual bool Read(void* data, long long size, long long* read);
    virtual const char* GetName();
    virtual bool HasBuffers() { return true; }
    virtual bool ReadBuffer(long long size, videodecoder::FBuff** buffer);
    virtual bool IsAsync() { return true; }
    virtual void Unk34() {}
    virtual bool Unk38() { return false; }
    virtual unsigned long long Unk3C() { return 0; }
    virtual unsigned int Unk40(int unk);
    virtual unsigned int Unk44(int unk);
    virtual bool IsAdaptive() { return false; }
    virtual void GetError(videodecoder::DecoderError& error) const;

protected:
    virtual __declspec(weak) ~LoadedVideoStream();

private:
    s64 m_position;
    s64 m_size;
    void* m_data;
    bbool m_isOpen;
    Path m_path;
};

}  // namespace engine

#endif  // ENGINE_LOADED_VIDEO_STREAM_H
