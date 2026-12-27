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
    virtual void Unk08() = 0;
    virtual const char* GetId() = 0;
    virtual unsigned int GetBandwidth() = 0;
    virtual const char* GetBaseURL() = 0;
    virtual const ByteRange& GetInitializationRange() = 0;
    virtual const ByteRange& GetIndexRange() = 0;
};

class AdaptationSet {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual const char* GetMimeType() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual void Unk1C() = 0;
    virtual void Unk20() = 0;
    virtual void Unk24() = 0;
    virtual void Unk28() = 0;
    virtual int Unk2C() = 0;
    virtual unsigned int GetRepresentationCount() = 0;
    virtual Representation* GetRepresentation(unsigned int index) = 0;
};

class Period {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual unsigned int GetAdaptationSetCount() = 0;
    virtual AdaptationSet* GetAdaptationSet(unsigned int index) = 0;
};

class MPD {
public:
    virtual void Unk08() = 0;
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0;
    virtual void Unk14() = 0;
    virtual void Unk18() = 0;
    virtual Period* GetPeriod() = 0;
};

}  // namespace videodecoder

#endif
