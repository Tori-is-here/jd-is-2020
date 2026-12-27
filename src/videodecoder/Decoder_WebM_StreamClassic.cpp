#include "Decoder_WebM_StreamClassic.h"
#include "InStream.h"
#include "Log.h"

#include <algorithm>

namespace videodecoder {

Decoder_WebM_StreamClassic::Decoder_WebM_StreamClassic()
    : m_reader(&m_cache), m_stream(NULL), m_bitRate(0), m_starving(false), m_starting(true), m_readAhead(false)
{
}

bool Decoder_WebM_StreamClassic::Init(InStream* stream, const DecoderConfig* config)
{
    m_stream = stream;
    bool result = m_reader.Init(stream, *config) == MkvReaderResult_Ok;
    if (result)
    {
        SetStarving(m_stream->Unk38());
        m_cache.SetPosition(0);
    }
    return result && InitState();
}

void Decoder_WebM_StreamClassic::Shutdown()
{
    m_state.Shutdown();
    m_reader.Shutdown();
    m_stream = NULL;
}

void Decoder_WebM_StreamClassic::Update()
{
    m_cache.Update();
    if (m_starving)
    {
        int total;
        int loaded;
        m_cache.GetLineCounts(total, loaded);
        bool isReady = loaded > 4;
        bool isAllLoaded = loaded == total;
        if (isReady)
        {
            unsigned int unk40 = m_stream->Unk40(5);
            unsigned long long unk3C = m_stream->Unk3C();
            long long position = m_starting ? 0 : m_cache.GetPosition();
            unsigned long long remaining = std::max<long long>(0, m_stream->GetSize() - position);
            isReady = remaining * unk40 > unk3C * m_bitRate;
            if (isReady)
                m_starting = false;
        }
        SetStarving(!isReady && !isAllLoaded && m_stream->Unk38());
    }
}

bool Decoder_WebM_StreamClassic::AdvanceToNextBlock()
{
    bool failed = true;
    if (!m_starving)
    {
        const mkvparser::BlockEntry* block = GetNextBlock();
        failed = (!block && !m_state.m_endOfFile) || !IsBlockLoaded(block);
        if (!failed)
            m_state.m_block = block;
        else
            SetStarving(m_stream->Unk38());
    }
    return !failed;
}

static int GetFrame(const mkvparser::CuePoint* cue, const mkvparser::Segment* segment, double framesPerSecond)
{
    double time = cue->GetTime(segment) / 1000000000.0;
    return time * framesPerSecond;
}

static int GetFrame(const mkvparser::BlockEntry* entry, double framesPerSecond)
{
    const mkvparser::Block* block = entry->GetBlock();
    double time = block->GetTime(entry->GetCluster()) / 1000000000.0;
    return time * framesPerSecond;
}

































Decoder_WebM_Stream::SeekResult Decoder_WebM_StreamClassic::DoSeek(int frame, bool unk, int trackNumber, int* found)
{
    SeekResult result = SeekResult_EndOfStream;
    const mkvparser::Cues* cues = m_state.m_segment->GetCues();
    if (!cues)
        DECODER_LOG(LogLevel_Low, "Can't seek because the stream does not contain cues");
    if (cues)
    {
        const mkvparser::VideoTrack* track = static_cast<const mkvparser::VideoTrack*>(m_state.m_segment->GetTracks()->GetTrackByNumber(trackNumber));
        double framesPerSecond = track->GetFrameRate() > 0.0 ? track->GetFrameRate() : 25.0;
        long long time = frame / framesPerSecond * 1000000000.0;
        const mkvparser::CuePoint* cue = NULL;
        const mkvparser::CuePoint::TrackPosition* position = NULL;
        bool hasCue = cues->Find(time, track, cue, position);


        if (!hasCue || !cue || !position)
            DECODER_LOG(LogLevel_Low, "Couldn't find key frame for requested seek position");
        if (hasCue && cue && position)
        {
            *found = GetFrame(cue, m_state.m_segment, framesPerSecond);
            if (unk && *found < frame)
            {
                cue = cues->GetNext(cue);
                if (cue)
                {
                    position = cue->Find(track);
                    if (!position)
                        DECODER_LOG(LogLevel_Low, "Couldn't find track when seeking a frame ahead");


                    if (position)
                    {
                        *found = GetFrame(cue, m_state.m_segment, framesPerSecond);
                        result = SeekResult_Ok;
                    }
                }
                else
                {
                    DECODER_LOG(LogLevel_Low, "Couldn't find cue when seeking a frame ahead %d on %s", frame, m_reader.GetName());
                    result = SeekResult_Failed;
                }
            }
            else
            {
                result = SeekResult_Ok;
            }
        }
        if (result == SeekResult_Ok)
        {
            result = SeekResult_EndOfStream;
            const mkvparser::BlockEntry* entry = cues->GetBlock(cue, position);




            if (!entry)
                DECODER_LOG(LogLevel_Low, "WebM parse error: Couldn't find block containing frame to seek to.");
            if (entry)
            {
                const mkvparser::Block* block = entry->GetBlock();
                if (!block)
                    DECODER_LOG(LogLevel_Low, "WebM parse error: Couldn't find block to derive frame time from.");
                if (block)
                {
                    *found = GetFrame(entry, framesPerSecond);
                    long status = entry->GetCluster()->Load();



                    if (status != 0)
                        DECODER_LOG(LogLevel_Low, "WebM parse error: Failed to load cluster containing the frame to seek to.");
                    if (status == 0)
                    {
                        m_state.m_block = entry;
                        result = SeekResult_Ok;
                    }
                }
            }
        }
    }
    return result;
}

void Decoder_WebM_StreamClassic::Resume()
{
    if (m_starving)
        m_readAhead = true;
    else
        m_cache.StartReadAhead();
}

void Decoder_WebM_StreamClassic::Pause()
{
    if (m_starving)
        m_readAhead = false;
    else
        m_cache.StopReadAhead();
}

bool Decoder_WebM_StreamClassic::CanSeek()
{
    if (m_state.m_segment)
        return m_state.m_segment->GetCues() != NULL;
    return false;
}

int Decoder_WebM_StreamClassic::GetBufferedPercent()
{
    int total = 0;
    int loaded = 0;
    m_cache.GetLineCounts(total, loaded);
    return loaded * 100 / total;
}



















bool Decoder_WebM_StreamClassic::InitState()
{
    if (!m_state.m_segment)
    {
        m_state.Init(&m_reader);
        if (!m_state.m_segment)
        {
            DECODER_LOG(LogLevel_Low, "Decoder_WebM_StreamClassic::InitState() m_state.Init failed. Call Shutdown() before!");
            return false;
        }

        long long total;
        long long available;
        m_reader.Length(&total, &available);
        const mkvparser::Segment* segment = m_state.m_segment;
        double timeCodeScale = m_state.m_segment->GetInfo()->GetTimeCodeScale();
        float duration = segment->GetDuration() / timeCodeScale / 1000.0;
        m_bitRate = 8.0 * total / duration;
    }
    else
    {
        DECODER_LOG(LogLevel_Low, "Decoder_WebM_StreamClassic::InitState() called on already initialized object. Call Shutdown() before!");
        return false;
    }
    return true;
}

const mkvparser::BlockEntry* Decoder_WebM_StreamClassic::GetFirstBlock()
{
    DECODER_ASSERT(!m_state.m_block, "First block already loaded. Unexpected behavior.");




    const mkvparser::Cluster* cluster = NULL;
    long status = m_state.m_segment->ParseFirst(cluster);
    if (status == 0)
    {
        if (cluster)
        {
            const mkvparser::BlockEntry* entry = NULL;
            if (cluster->GetFirst(entry) == 0)
                return entry;
        }
        else
        {
            DECODER_ERROR("Unexpected error parsing first cluster in a webm file.");
            return NULL;
        }
    }
    else if (status < 0)
    {
        DECODER_LOG(LogLevel_Low, "WebM parse error: Error parsing first cluster in a webm file.");
        return NULL;
    }
    m_state.m_endOfFile = true;
    return NULL;
}














const mkvparser::BlockEntry* Decoder_WebM_StreamClassic::GetNextBlock()
{
    if (m_state.m_block)
    {
        const mkvparser::Cluster* cluster = m_state.m_block->GetCluster();
        const mkvparser::BlockEntry* next = NULL;
        long status = cluster->GetNext(m_state.m_block, next);
        if (status == 0 && next)
            return next;
        if (status < 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Couldn't get next block from webm file.");
            return NULL;
        }







        const mkvparser::Cluster* nextCluster = NULL;
        status = m_state.m_segment->ParseNext(m_state.m_block->GetCluster(), nextCluster);
        if (status == 0)
        {
            if (nextCluster)
            {
                if (nextCluster->GetFirst(next) == 0)
                    return next;
                DECODER_LOG(LogLevel_Low, "WebM parse error: Error getting first block from the cluster.");

                return NULL;
            }
            else
            {
                DECODER_ERROR("Unexpected error parsing next cluster in a webm file.");
                return NULL;
            }
        }
        else if (status < 0)
        {
            DECODER_LOG(LogLevel_Low, "WebM parse error: Error parsing next cluster in a webm file.");
            return NULL;
        }
        m_state.m_endOfFile = true;
        return NULL;
    }
    return GetFirstBlock();
}

bool Decoder_WebM_StreamClassic::IsBlockLoaded(const mkvparser::BlockEntry* entry)
{
    bool result = true;
    if (entry)
    {
        const mkvparser::Block* block = entry->GetBlock();
        result = m_cache.IsLoaded(block->m_start, block->m_size);
    }
    return result;
}

void Decoder_WebM_StreamClassic::SetStarving(bool starving)
{
    if (starving && !m_starving)
    {
        m_readAhead = m_cache.IsReadingAhead();
        m_cache.StartReadAhead();
    }
    else if (!starving && m_starving)
    {
        if (m_readAhead)
            m_cache.StartReadAhead();
        else
            m_cache.StopReadAhead();
    }
    m_starving = starving;
}

}  // namespace videodecoder
