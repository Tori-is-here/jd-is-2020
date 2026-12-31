#ifndef VIDEODECODER_MPD_H
#define VIDEODECODER_MPD_H

namespace videodecoder {

// A media presentation description: the list of versions a streamed video has.
// MPEG-DASH defines the names of its parts.

struct ByteRange {
    unsigned int m_first;
    unsigned int m_last;
};

class Representation {
public:
    virtual ~Representation() {}
    virtual unsigned int GetId() = 0;
    virtual unsigned int GetBandwidth() = 0;
    virtual const char* GetBaseURL() = 0;
    virtual const ByteRange& GetInitializationRange() = 0;
    virtual const ByteRange& GetIndexRange() = 0;
};

class AdaptationSet {
public:
    virtual ~AdaptationSet() {}
    virtual unsigned int GetId() = 0;
    virtual const char* GetMimeType() = 0;
    virtual const char* GetCodecs() = 0;
    virtual unsigned int GetWidth() = 0;
    virtual unsigned int GetHeight() = 0;
    virtual unsigned int GetFrameRate() = 0;
    virtual bool HasSubsegmentAlignment() = 0;
    virtual unsigned int GetSubsegmentStartsWithSap() = 0;
    virtual bool HasBitstreamSwitching() = 0;
    virtual unsigned int GetRepresentationCount() = 0;
    virtual Representation* GetRepresentation(unsigned int index) = 0;
};

class Period {
public:
    virtual ~Period() {}
    virtual unsigned int GetId() = 0;
    virtual float GetStart() = 0;
    virtual float GetDuration() = 0;
    virtual unsigned int GetAdaptationSetCount() = 0;
    virtual AdaptationSet* GetAdaptationSet(unsigned int index) = 0;
};

class MPD {
public:
    virtual ~MPD() {}
    virtual const char* GetBaseURL() = 0;
    virtual int IsStatic() = 0;
    virtual float GetMinBufferTime() = 0;
    virtual float GetDuration() = 0;
    virtual Period* GetPeriod() = 0;
};

}  // namespace videodecoder

#endif
