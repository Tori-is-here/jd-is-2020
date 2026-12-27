#include "Decoder_WebM_StreamAdaptiveFile.h"
#include "Log.h"

#include <algorithm>

namespace videodecoder {

Decoder_WebM_StreamAdaptiveFile::Decoder_WebM_StreamAdaptiveFile(const RepresentationRuntimeData& representation)
    : m_representation(representation), m_reader(&m_cache), m_time(0), m_track(NULL), m_initialized(false)
{
}

bool Decoder_WebM_StreamAdaptiveFile::Init(const DecoderConfig& config)
{
    bool result = m_reader.Init(m_representation.m_stream, config) == MkvReaderResult_Ok;
    if (result)
    {
        if (m_representation.m_initializationRange.m_last == m_representation.m_indexRange.m_first)
        {
            m_cache.Prefetch(m_representation.m_initializationRange.m_first, m_representation.m_indexRange.m_last - m_representation.m_initializationRange.m_first + 32);
        }
        else
        {
            m_cache.Prefetch(m_representation.m_initializationRange.m_first, m_representation.m_initializationRange.m_last - m_representation.m_initializationRange.m_first + 32);
            m_cache.Prefetch(m_representation.m_indexRange.m_first, m_representation.m_indexRange.m_last - m_representation.m_indexRange.m_first);
        }
    }
    return result;
}

void Decoder_WebM_StreamAdaptiveFile::Shutdown()
{
    m_initialized = false;
    m_state.Shutdown();
    m_reader.Shutdown();
}

bool Decoder_WebM_StreamAdaptiveFile::InitState()
{
    bool result = m_state.Init(&m_reader);
    if (m_representation.m_initializationRange.m_last == m_representation.m_indexRange.m_first)
    {
        m_cache.Discard(m_representation.m_initializationRange.m_first, m_representation.m_indexRange.m_last - m_representation.m_initializationRange.m_first + 32);
    }
    else
    {
        m_cache.Discard(m_representation.m_initializationRange.m_first, m_representation.m_initializationRange.m_last - m_representation.m_initializationRange.m_first + 32);
        m_cache.Discard(m_representation.m_indexRange.m_first, m_representation.m_indexRange.m_last - m_representation.m_indexRange.m_first);
    }
    if (result)
    {
        m_track = GetSegment()->GetTracks()->GetTrackByType(mkvparser::Track::kVideo);
        result = m_track != NULL;
    }
    m_initialized = result && GetSegment() && GetCues();
    return result;
}





































bool Decoder_WebM_StreamAdaptiveFile::Activate(long long start, long long end, long long _targetActivationTimeNs)
{
    DECODER_ASSERT(_targetActivationTimeNs >= start && _targetActivationTimeNs < end, "Invalid input parameter: _targetActivationTimeNs");

    PrefetchRequests::iterator i = std::find_if(m_requests.begin(), m_requests.end(), HasTimes(start, end));
    DECODER_ASSERT(i != m_requests.end(), "PrefetchRequest is expected to exist!");
    bool result = false;
    if (m_cache.IsLoaded(i->m_position, i->m_size))
    {
        const mkvparser::CuePoint* cue = i->m_cue;
        while (cue && cue->GetTime(GetSegment()) != _targetActivationTimeNs && cue != i->m_endCue)
            cue = GetCues()->GetNext(cue);




        if (cue == i->m_endCue)
            DECODER_LOG(LogLevel_Low, "In Decoder_WebM_StreamAdaptiveFile::Activate(), invalid input parameter (_targetActivationTimeNs)");
        if (cue != i->m_endCue)
        {
            const mkvparser::CuePoint::TrackPosition* position = cue->Find(m_track);


            if (!position)
                DECODER_LOG(LogLevel_Low, "In Decoder_WebM_StreamAdaptiveFile::Activate(), cue point does not contain track position for track %d", m_track->GetNumber());
            if (position)
            {
                const mkvparser::BlockEntry* block = GetSegment()->GetBlock(*cue, *position);
                if (!block)
                    DECODER_LOG(LogLevel_Low, "In Decoder_WebM_StreamAdaptiveFile::Activate(), failed to get the block corresponding to given cue point and track position");
                if (block)
                {
                    SetCurrentBlock(block);
                    result = true;
                }
            }
        }
    }
    return result;
}

void Decoder_WebM_StreamAdaptiveFile::Update(long long time)
{
    m_cache.Update();
    m_time = time;
}

bool Decoder_WebM_StreamAdaptiveFile::AdvanceToNextBlock()
{
    const mkvparser::BlockEntry* block = GetNextBlock();
    bool failed = (!block && !m_state.m_endOfFile) || !IsBlockLoaded(block);
    if (!failed)
        SetCurrentBlock(block);
    return !failed;
}








const mkvparser::CuePoint* Decoder_WebM_StreamAdaptiveFile::FindCuePointForTime(long long start, long long end, long long time, bool nextIfLater, bool allowEnd)
{
    PrefetchRequests::const_iterator i = std::find_if(m_requests.begin(), m_requests.end(), HasTimes(start, end));
    DECODER_ASSERT(i != PrefetchRequests::const_iterator(m_requests.end()), "PrefetchRequest is expected to exist!");
    const mkvparser::CuePoint* cue = i->m_cue;
    const mkvparser::CuePoint* last = cue;
    const mkvparser::CuePoint* found = cue;
    while (cue && cue->GetTime(GetSegment()) < time)
    {
        found = cue;
        if (cue != i->m_endCue)
        {
            last = cue;
            cue = GetCues()->GetNext(cue);
        }
        else
        {
            cue = NULL;
        }
    }
    if (nextIfLater && found && found->GetTime(GetSegment()) <= time && found != i->m_endCue)
    {
        found = GetCues()->GetNext(found);
        if (found && found != i->m_endCue)
            last = found;
    }
    found = found != i->m_endCue ? found : NULL;
    last = allowEnd ? last : found;
    return last;
}





void Decoder_WebM_StreamAdaptiveFile::RetirePrefetchRequest(long long start, long long end)
{
    PrefetchRequests::iterator i = std::find_if(m_requests.begin(), m_requests.end(), HasTimes(start, end));
    DECODER_ASSERT(i != m_requests.end(), "PrefetchRequest is expected to exist!");
    m_cache.Discard(i->m_position, i->m_size);
    m_requests.erase(i);
}

bool Decoder_WebM_StreamAdaptiveFile::Prefetch(long long start, long long& end)
{
    bool result = false;
    PrefetchRequest request;
    if (CollectCuesToPrefetch(start, end, request) && m_cache.Prefetch(request.m_position, request.m_size))
    {
        m_requests.push_back(request);
        result = true;
    }
    return result;
}





bool Decoder_WebM_StreamAdaptiveFile::IsPrefetchRequestFinished(long long start, const long long& end) const
{
    PrefetchRequests::const_iterator i = std::find_if(m_requests.begin(), m_requests.end(), HasTimes(start, end));
    DECODER_ASSERT(i != m_requests.end(), "PrefetchRequest is expected to exist!");
    if (i != m_requests.end())
        return m_cache.IsLoaded(i->m_position, i->m_size);
    return true;
}

long long Decoder_WebM_StreamAdaptiveFile::GetDuration() const
{
    return GetSegment() ? GetSegment()->GetDuration() : 0;
}

bool Decoder_WebM_StreamAdaptiveFile::EstimateBuffer(double maxLoadTime, long long time, unsigned int bitRate, long long buffered, BufferEstimate* estimate) const
{
    const mkvparser::Cues* cues = GetCues();
    const mkvparser::CuePoint* cue = NULL;
    const mkvparser::CuePoint::TrackPosition* position = NULL;
    if (cues->Find(time, m_track, cue, position))
    {
        double loadTime = 0.0;
        long long duration = 0;
        do
        {
            PrefetchRequest request;
            GetPrefetchRequestDescForCuePoint(cue, request);
            float seconds = static_cast<float>(request.m_size * 8) / static_cast<float>(bitRate);
            cue = request.m_endCue;
            duration += request.m_end - request.m_start;
            loadTime += seconds;
        } while (cue && loadTime < maxLoadTime);
        estimate->m_time = buffered + (duration - static_cast<long long>(1000000000.0 * loadTime));
        estimate->m_loadTime = loadTime;
        return true;
    }
    return false;
}
















void Decoder_WebM_StreamAdaptiveFile::GetPrefetchRequestDescForCuePoint(const mkvparser::CuePoint* cue, PrefetchRequest& request) const
{
    DECODER_ASSERT(cue, "cue point must exist");
    request.m_start = cue->GetTime(GetSegment());
    request.m_position = GetCuePointOffsetInFile(cue);
    request.m_cue = cue;
    request.m_endCue = GetCues()->GetNext(cue);
    request.m_end = request.m_endCue ? request.m_endCue->GetTime(GetSegment()) : GetSegment()->GetDuration();
    request.m_size = GetCuePointOffsetInFile(request.m_endCue) - request.m_position;
}




bool Decoder_WebM_StreamAdaptiveFile::CollectCuesToPrefetch(long long start, long long& end, PrefetchRequest& request) const
{
    const mkvparser::Cues* cues = GetCues();
    const mkvparser::CuePoint* cue = NULL;
    const mkvparser::CuePoint::TrackPosition* position = NULL;
    bool result = cues->Find(start, m_track, cue, position);
    if (result)
    {
        GetPrefetchRequestDescForCuePoint(cue, request);
        while (request.m_endCue && request.m_end < end)
        {
            PrefetchRequest next;
            GetPrefetchRequestDescForCuePoint(request.m_endCue, next);
            request.Append(next);
        }
        DECODER_ASSERT(start == request.m_start, "Start times do not match!");
        end = request.m_end;
    }
    return result;
}

static bool EndAtSamePosition(const mkvparser::ElementHeader& a, const mkvparser::ElementHeader& b)
{
    return a.GetEnd() == b.GetEnd();
}






// Where the data of a cue point starts, or where the clusters end without one
long long Decoder_WebM_StreamAdaptiveFile::GetCuePointOffsetInFile(const mkvparser::CuePoint* cue) const
{
    if (cue)
    {
        const mkvparser::CuePoint::TrackPosition* position = cue->Find(m_track);
        DECODER_ASSERT(position, "track position for video track is expected to exist!");
        return GetSegment()->GetPayload() + position->m_pos;
    }
    const mkvparser::ElementHeader& cues = GetCues()->m_header;
    const mkvparser::ElementHeader& segment = GetSegment()->m_header;
    if (EndAtSamePosition(segment, cues))
        return GetCues()->m_header.GetStart();
    return GetSegment()->m_header.GetEnd();
}

void Decoder_WebM_StreamAdaptiveFile::SetCurrentBlock(const mkvparser::BlockEntry* block)
{
    m_state.m_block = block;
    if (block)
    {
        const mkvparser::Block* data = block->GetBlock();
        m_time = data->GetTime(block->GetCluster());
    }
}















static const mkvparser::BlockEntry* GetFirstBlockFromCluster(const mkvparser::Cluster* cluster)
{
    if (cluster)
    {
        const mkvparser::BlockEntry* block = NULL;
        if (cluster->GetFirst(block) == 0)
            return block;
        DECODER_LOG(LogLevel_Low, "WebM parse error: Error getting first block from a cluster.");

        return NULL;
    }
    else
    {
        DECODER_ERROR("Unexpected error parsing first cluster in a webm file.");
        return NULL;
    }
}

static bool IsInClusters(long long position, const mkvparser::Segment* segment)
{
    const mkvparser::ElementHeader& header = segment->m_header;
    const mkvparser::ElementHeader& cues = segment->GetCues()->m_header;
    return position >= segment->GetFirstClusterPos() && position < header.GetEnd() && (position < cues.m_start || position >= cues.GetEnd());
}






const mkvparser::BlockEntry* Decoder_WebM_StreamAdaptiveFile::GetFirstBlockFromNextCluster(const mkvparser::Cluster* cluster)
{
    long long position;
    if (cluster)
        position = cluster->GetElementStart() + cluster->GetElementSize() + 1;
    else
        position = GetSegment()->GetFirstClusterPos();
    bool isInClusters = IsInClusters(position, GetSegment());
    if (isInClusters && m_cache.IsLoaded(position, 1))
    {
        const mkvparser::Cluster* next = NULL;
        long status = cluster ? GetSegment()->ParseNext(cluster, next) : GetSegment()->ParseFirst(next);
        if (status == 0)
        {
            return GetFirstBlockFromCluster(next);
        }
        else if (status < 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Error parsing next cluster in a webm file.");
            return NULL;
        }
        m_state.m_endOfFile = true;
    }
    else if (!isInClusters)
    {
        m_state.m_endOfFile = true;
    }
    return NULL;
}







const mkvparser::BlockEntry* Decoder_WebM_StreamAdaptiveFile::GetNextBlock()
{
    if (GetCurrentBlock())
    {
        const mkvparser::Cluster* cluster = GetCurrentBlock()->GetCluster();
        const mkvparser::BlockEntry* next = NULL;
        long status = cluster->GetNext(m_state.m_block, next);
        if (status == 0 && next)
            return next;
        if (status < 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Couldn't get next block from webm file.");
            return NULL;
        }
        return GetFirstBlockFromNextCluster(cluster);
    }
    return GetFirstBlockFromNextCluster(NULL);
}

bool Decoder_WebM_StreamAdaptiveFile::IsBlockLoaded(const mkvparser::BlockEntry* entry) const
{
    bool result = true;
    if (entry)
    {
        const mkvparser::Block* block = entry->GetBlock();
        result = m_cache.IsLoaded(block->m_start, block->m_size);
    }
    return result;
}

}  // namespace videodecoder
