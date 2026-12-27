#ifndef VIDEODECODER_INSTREAM_MPD_H
#define VIDEODECODER_INSTREAM_MPD_H

#include "InStream.h"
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
    const char* m_id;
};

// Reads a video that has several versions, sorted from low to high bandwidth
class InStream_MPD : public InStream {
public:
    InStream_MPD(MPD* mpd, InStreamCreator* factory);

    virtual void Release();
    virtual int Unk0C() { return 0; }
    virtual void Unk10() {}
    virtual int Unk14();
    virtual unsigned long long Unk18();
    virtual int Unk1C() { return 0; }
    virtual int Unk20() { return 0; }
    virtual const char* GetName();
    virtual int Unk28() { return 0; }
    virtual int Unk2C() { return 0; }
    virtual int Unk30() { return 0; }
    virtual void Unk34();
    virtual bool Unk38();
    virtual unsigned long long Unk3C() { return 0; }
    virtual int Unk40() { return 0; }
    virtual int Unk44() { return 0; }
    virtual bool Unk48() { return true; }
    virtual void GetError(DecoderError& error) const;
    virtual ~InStream_MPD();

private:
    void Init(MPD* mpd, InStreamCreator* factory);

    typedef std::vector<RepresentationRuntimeData, Allocator<RepresentationRuntimeData, MemoryTag_Cache> > List;

    List m_representations;
};

}  // namespace videodecoder

#endif
