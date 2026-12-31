#ifndef VIDEODECODER_DECODER_WEBM_STREAMADAPTIVEFILE_H
#define VIDEODECODER_DECODER_WEBM_STREAMADAPTIVEFILE_H

#include "Decoder_WebM_MkvReader.h"
#include "Decoder_WebM_MkvReaderCacheAdaptive.h"
#include "Decoder_WebM_ParsingState.h"
#include "InStream_MPD.h"
#include "Memory.h"

#include <deque>

namespace videodecoder {

// How much of the video is there, and for how long that is enough
struct BufferEstimate {
    BufferEstimate() : m_time(0), m_loadTime(0.0) {}

    long long m_time;
    double m_loadTime;
};

// One version of a video whose quality can change
class Decoder_WebM_StreamAdaptiveFile {
public:
    Decoder_WebM_StreamAdaptiveFile(const RepresentationRuntimeData& representation);

    bool Init(const DecoderConfig& config);
    void Shutdown();
    // Reads the file's headers, after Init() asked for them
    bool InitState();
    // Goes to a time, in a part of the file that has been loaded
    bool Activate(long long start, long long end, long long _targetActivationTimeNs);
    void Update(long long time);
    bool AdvanceToNextBlock();

    const mkvparser::CuePoint* FindCuePointForTime(long long start, long long end, long long time, bool nextIfLater, bool allowEnd);
    void RetirePrefetchRequest(long long start, long long end);
    // Starts to load a part of the file. Returns where it ends in the end parameter.
    bool Prefetch(long long start, long long& end);
    bool IsPrefetchRequestFinished(long long start, const long long& end) const;
    long long GetDuration() const;
    bool EstimateBuffer(double maxLoadTime, long long time, unsigned int bitRate, long long buffered, BufferEstimate* estimate) const;

    bool IsInitialized() const { return m_initialized; }
    long long GetTime() const { return m_time; }
    mkvparser::Segment* GetSegment() const { return m_state.GetSegment(); }
    const mkvparser::Cues* GetCues() const { return m_state.GetSegment()->GetCues(); }
    const mkvparser::BlockEntry* GetCurrentBlock() const { return m_state.GetCurrentBlock(); }
    bool IsEndOfFile() const { return m_state.m_endOfFile; }
    mkvparser::IMkvReader* GetReader() { return &m_reader; }
    unsigned int GetId() const { return m_representation.m_id; }
    unsigned int GetStreamUnk40() const { return m_representation.m_stream->Unk40(5); }
    unsigned int GetStreamUnk44() const { return m_representation.m_stream->Unk44(5); }

private:
    // A part of the file that is being loaded or used, made of whole cues
    struct PrefetchRequest {
        void Append(const PrefetchRequest& x)
        {
            m_end = x.m_end;
            m_size += x.m_size;
            m_endCue = x.m_endCue;
        }

        long long m_start;
        long long m_end;
        long long m_position;
        unsigned int m_size;
        const mkvparser::CuePoint* m_cue;
        const mkvparser::CuePoint* m_endCue;
    };

    struct HasTimes {
        HasTimes(long long start, long long end) : m_start(start), m_end(end) {}
        bool operator()(const PrefetchRequest& x) const { return m_start == x.m_start && m_end == x.m_end; }

        long long m_start;
        long long m_end;
    };

    typedef std::deque<PrefetchRequest, Allocator<PrefetchRequest, MemoryTag_Cache> > PrefetchRequests;

    void GetPrefetchRequestDescForCuePoint(const mkvparser::CuePoint* cue, PrefetchRequest& request) const;
    bool CollectCuesToPrefetch(long long start, long long& end, PrefetchRequest& request) const;
    long long GetCuePointOffsetInFile(const mkvparser::CuePoint* cue) const;
    void SetCurrentBlock(const mkvparser::BlockEntry* block);
    const mkvparser::BlockEntry* GetFirstBlockFromNextCluster(const mkvparser::Cluster* cluster);
    const mkvparser::BlockEntry* GetNextBlock();
    bool IsBlockLoaded(const mkvparser::BlockEntry* block) const;

    RepresentationRuntimeData m_representation;
    Decoder_WebM_MkvReaderCacheAdaptive m_cache;
    MkvReader<Decoder_WebM_MkvReaderCacheAdaptive> m_reader;
    ParsingState m_state;
    long long m_time;
    const mkvparser::Track* m_track;
    bool m_initialized;
    PrefetchRequests m_requests;
};

}  // namespace videodecoder

#endif
