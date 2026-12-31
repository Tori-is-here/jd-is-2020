#ifndef VIDEODECODER_INSTREAM_MPD_H
#define VIDEODECODER_INSTREAM_MPD_H

#include "InStream.h"
#include "InStreamCreator_MPD.h"
#include "MPD.h"
#include "Memory.h"

#include <vector>

namespace videodecoder {

// A version of the video, with the stream that reads it
struct RepresentationRuntimeData {
    bool operator<(const RepresentationRuntimeData& x) const { return m_bandwidth < x.m_bandwidth; }

    unsigned int m_bandwidth;
    ByteRange m_initializationRange;
    ByteRange m_indexRange;
    InStream* m_stream;
    unsigned int m_id;
};

// Reads a video that has several versions, sorted from low to high bandwidth
class InStream_MPD : public InStream {
public:
    typedef std::vector<RepresentationRuntimeData, Allocator<RepresentationRuntimeData, MemoryTag_Cache> > List;

    InStream_MPD(MPD* mpd, InStreamCreator_MPD* factory);

    virtual void Release();
    virtual int Open() { return 0; }
    virtual void Close() {}
    virtual int IsOpen();
    virtual long long GetSize();
    virtual bool Seek(long long) { return false; }
    virtual bool Read(void*, long long, long long*) { return false; }
    virtual const char* GetName();
    virtual bool HasBuffers() { return false; }
    virtual bool ReadBuffer(long long, FBuff**) { return false; }
    virtual bool IsAsync() { return false; }
    virtual void Unk34();
    virtual bool Unk38();
    virtual unsigned long long Unk3C() { return 0; }
    virtual unsigned int Unk40(int) { return 0; }
    virtual unsigned int Unk44(int) { return 0; }
    virtual bool IsAdaptive() { return true; }
    virtual void GetError(DecoderError& error) const;
    virtual ~InStream_MPD();

    List& GetRepresentations() { return m_representations; }

private:
    void Init(MPD* mpd, InStreamCreator_MPD* factory);

    List m_representations;
};

}  // namespace videodecoder

#endif
