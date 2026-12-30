#ifndef ENGINE_FILE_VIDEO_STREAM_H
#define ENGINE_FILE_VIDEO_STREAM_H

#include "Path.h"
#include "../videodecoder/InStream.h"

namespace engine {

class BaseFile;

// Reads a file of the game
class FileVideoStream : public videodecoder::InStream {
public:
    FileVideoStream(const Path& path);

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
    virtual ~FileVideoStream();

private:
    u64 m_position;
    u64 m_size;
    BaseFile* m_file;
    Path m_path;
};

}  // namespace engine

#endif  // ENGINE_FILE_VIDEO_STREAM_H
