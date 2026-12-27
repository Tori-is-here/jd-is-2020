#ifndef VIDEODECODER_INSTREAM_H
#define VIDEODECODER_INSTREAM_H

namespace videodecoder {

class FBuff;

struct DecoderError {
    DecoderError() : m_code(0), m_unk4(0) {}
    DecoderError(int code) : m_code(code), m_unk4(0) {}

    int m_code;
    int m_unk4;
};

// Where a decoder gets a video's data from
class InStream {
public:
    virtual void Release() = 0;
    virtual int Open() = 0;
    virtual void Close() = 0;
    virtual int IsOpen() = 0;
    virtual long long GetSize() = 0;
    virtual bool Seek(long long position) = 0;
    virtual bool Read(void* data, long long size, long long* read) = 0;
    virtual const char* GetName() = 0;
    // Whether the stream reads into its own buffers, and not into the caller's
    virtual bool HasBuffers() = 0;
    virtual bool ReadBuffer(long long size, FBuff** buffer) = 0;
    virtual bool IsAsync() = 0;
    virtual void Unk34() = 0;
    virtual bool Unk38() = 0;
    virtual unsigned long long Unk3C() = 0;
    virtual unsigned int Unk40(int unk) = 0;
    virtual unsigned int Unk44(int unk) = 0;
    virtual bool IsAdaptive() = 0;
    virtual void GetError(DecoderError& error) const = 0;

protected:
    virtual ~InStream() {}
};

// Opens the stream of a new video clip
class InStreamCreator {
public:
    virtual void Unk08() = 0;
    virtual InStream* Create() = 0;
    virtual InStream* CreateInStream(const char* url) = 0;
};

}  // namespace videodecoder

#endif
