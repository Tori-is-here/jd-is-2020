#ifndef ENGINE_PLEO_DASH_H
#define ENGINE_PLEO_DASH_H

#include "String8.h"
#include "Vector.h"
#include "../videodecoder/MPD.h"

namespace engine {

class Archive;
class Path;

// The versions of a video on the internet, as MPEG-DASH describes them. A
// PleoDashMpd has a period, which has sets of representations. The names of
// the members are those of MPEG-DASH, but which one is which is a guess

class PleoDashRepresentation : public videodecoder::Representation {
public:
    PleoDashRepresentation();
    virtual ~PleoDashRepresentation();
    virtual unsigned int GetId() { return m_id; }
    virtual unsigned int GetBandwidth() { return m_bandwidth; }
    virtual const char* GetBaseURL();
    virtual const videodecoder::ByteRange& GetInitializationRange();
    virtual const videodecoder::ByteRange& GetIndexRange();

    void Serialize(Archive& archive);

private:
    u32 m_id;
    u32 m_bandwidth;
    String8 m_baseUrl;
    videodecoder::ByteRange m_initializationRange;
    videodecoder::ByteRange m_indexRange;
};

class PleoDashAdaptationSet : public videodecoder::AdaptationSet {
public:
    PleoDashAdaptationSet();
    virtual ~PleoDashAdaptationSet();
    virtual unsigned int GetId() { return m_id; }
    virtual const char* GetMimeType();
    virtual const char* GetCodecs();
    virtual unsigned int GetWidth() { return m_width; }
    virtual unsigned int GetHeight() { return m_height; }
    virtual unsigned int GetFrameRate() { return m_frameRate; }
    virtual bool HasSubsegmentAlignment();
    virtual unsigned int GetSubsegmentStartsWithSap() { return m_subsegmentStartsWithSap; }
    virtual bool HasBitstreamSwitching();
    virtual unsigned int GetRepresentationCount();
    virtual videodecoder::Representation* GetRepresentation(unsigned int index);

    void Serialize(Archive& archive);

private:
    u32 m_id;
    String8 m_mimeType;
    String8 m_codecs;
    u32 m_width;
    u32 m_height;
    u32 m_frameRate;
    u32 m_subsegmentStartsWithSap;
    bool m_subsegmentAlignment;
    bool m_bitstreamSwitching;
    Vector<PleoDashRepresentation*> m_representations;
};

class PleoDashPeriod : public videodecoder::Period {
public:
    PleoDashPeriod();
    virtual ~PleoDashPeriod();
    virtual unsigned int GetId() { return m_id; }
    virtual float GetStart();
    virtual float GetDuration() { return m_duration; }
    virtual unsigned int GetAdaptationSetCount();
    virtual videodecoder::AdaptationSet* GetAdaptationSet(unsigned int index);

    void Serialize(Archive& archive);

private:
    u32 m_id;
    f32 m_start;
    f32 m_duration;
    Vector<PleoDashAdaptationSet*> m_adaptationSets;
};

class PleoDashMpd : public videodecoder::MPD {
public:
    PleoDashMpd(const Path& path);
    virtual ~PleoDashMpd();
    virtual const char* GetBaseURL();
    virtual int IsStatic() { return m_isStatic; }
    virtual float GetMinBufferTime();
    virtual float GetDuration();
    virtual videodecoder::Period* GetPeriod() { return m_period; }

    void Serialize(Archive& archive);
    bbool Load(const Path& path, bbool exists);

private:
    String8 m_baseUrl;
    bbool m_isStatic;
    f32 m_minBufferTime;
    f32 m_duration;
    PleoDashPeriod* m_period;
};

}  // namespace engine

#endif  // ENGINE_PLEO_DASH_H
